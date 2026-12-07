#include "AuthenticationSystem.h"
#include "HospitalSystem.h"
#include <cstdlib>
#include <exception>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#ifdef _WIN32
#include <conio.h>
#else
#include <termios.h>
#include <unistd.h>
#endif

std::string line(const std::string& prompt){std::cout<<prompt;std::string s;if(!std::getline(std::cin,s))std::exit(0);return s;}
std::string password(const std::string& prompt="Password: "){std::cout<<prompt<<std::flush;std::string s;
#ifdef _WIN32
 for(;;){int c=_getch();if(c=='\r')break;if(c==8){if(!s.empty()){s.pop_back();std::cout<<"\b \b"<<std::flush;}}else if(c==0||c==224){_getch();}else if(c>=32&&c<127){s+=static_cast<char>(c);std::cout<<'*'<<std::flush;}}
#else
 termios old{};bool tty=tcgetattr(STDIN_FILENO,&old)==0;
 if(tty){
  auto t=old;t.c_lflag &= static_cast<tcflag_t>(~(ECHO|ICANON));t.c_cc[VMIN]=1;t.c_cc[VTIME]=0;
  if(tcsetattr(STDIN_FILENO,TCSANOW,&t)!=0){std::cerr<<"Unable to read password from terminal.\n";return {};}
  for(;;){
   char c=0;
   if(!std::cin.get(c)){tcsetattr(STDIN_FILENO,TCSANOW,&old);std::exit(0);}
   if(c=='\n'||c=='\r')break;
   if(c==8||c==127){if(!s.empty()){s.pop_back();std::cout<<"\b \b"<<std::flush;}continue;}
   if(static_cast<unsigned char>(c)>=32&&static_cast<unsigned char>(c)<127){s+=c;std::cout<<'*'<<std::flush;}
  }
  if(tcsetattr(STDIN_FILENO,TCSANOW,&old)!=0){std::cerr<<"Unable to restore terminal settings.\n";std::exit(1);}
 }else if(!std::getline(std::cin,s))std::exit(0);
#endif
 std::cout<<'\n';return s;}
template<class T> T number(const std::string& prompt){for(;;){std::istringstream in(line(prompt));T v;char extra;if(in>>v && !(in>>extra))return v;std::cout<<"Invalid number. Try again.\n";}}
void result(const std::string& error){std::cout<<(error.empty()?"OK":error)<<"\n";}
void listPatients(const HospitalSystem& s){for(const auto& [id,p]:s.patients())std::cout<<id<<" | "<<p.name<<" | urgency "<<p.urgency<<" | wait "<<p.wait<<" | location "<<p.room<<(p.needs?" | waiting":"")<<'\n';if(s.patients().empty())std::cout<<"No patients.\n";}
void listMap(const HospitalSystem& s){for(const auto& [id,l]:s.graph().locations)std::cout<<id<<" | "<<l.name<<" | floor "<<l.floor<<" | ("<<l.x<<", "<<l.y<<")\n";for(const auto& [a,edges]:s.graph().edges)for(auto [b,c]:edges)if(a<b)std::cout<<a<<" <-> "<<b<<" | cost "<<c<<'\n';}
Patient patientInput(int id,bool needs=false){Patient p{};p.id=id;p.name=line("Name: ");p.urgency=number<int>("Urgency 1-5: ");p.wait=number<int>("Wait time: ");p.room=number<int>("Room/location ID: ");p.needs=needs;return p;}
Location locationInput(int id){Location l{};l.id=id;l.name=line("Name/type: ");l.x=number<double>("X: ");l.y=number<double>("Y: ");l.floor=number<int>("Floor: ");return l;}
void patients(HospitalSystem& s){for(;;){std::cout<<"\nPatients: 1 Add  2 Edit  3 Remove  4 Request  5 Mark assisted  6 List  7 Advance waiting time  0 Back\n";int c=number<int>("> ");if(!c)return;if(c==6){listPatients(s);continue;}if(c==7){result(s.advance(number<int>("Minutes: ")));continue;}if(c<1||c>5){std::cout<<"Unknown option\n";continue;}int id=number<int>("Patient ID: ");if(c==1)result(s.addPatient(patientInput(id)));else if(c==2){auto it=s.patients().find(id);if(it==s.patients().end())result("Patient not found");else result(s.editPatient(patientInput(id,it->second.needs)));}else if(c==3)result(s.removePatient(id));else result(s.request(id,c==4));}}
void mapMenu(HospitalSystem& s){for(;;){std::cout<<"\nMap: 1 Add location  2 Edit location  3 Remove location  4 Add connection  5 Remove connection  6 View  7 Find location  0 Back\n";int c=number<int>("> ");if(!c)return;if(c==6){listMap(s);continue;}if(c==7){std::cout<<(s.hasLocation(number<int>("Location ID: "))?"Found\n":"Not found\n");continue;}if(c>=1&&c<=3){int id=number<int>("Location ID: ");if(c==1)result(s.addLocation(locationInput(id)));else if(c==2)result(s.editLocation(locationInput(id)));else result(s.removeLocation(id));}else if(c==4||c==5){int a=number<int>("From ID: "),b=number<int>("To ID: ");double w=c==4?number<double>("Travel cost: "):0;result(s.connection(a,b,w,c==5));}else std::cout<<"Unknown option\n";}}
void navigation(HospitalSystem& s){std::cout<<"Nurse location: "<<s.nurse()<<'\n';auto p=s.next();if(!p){std::cout<<"No patients waiting.\n";return;}std::cout<<"Next: "<<p->name<<" (ID "<<p->id<<"), urgency "<<p->urgency<<", wait "<<p->wait<<", room "<<p->room<<'\n';auto r=s.route();if(!r.found){std::cout<<"No route available.\n";return;}std::cout<<"Route: ";for(int id:r.path)std::cout<<id<<" ("<<s.graph().locations.at(id).name<<") ";std::cout<<"\nCost: "<<r.cost<<'\n';if(line("Mark assisted and move nurse? (y/n): ")=="y")result(s.assistNext());}
int main(){
 const char* env=std::getenv("NURSEROUTE_PEPPER");
 std::string promptedPepper;
 if(!env||!*env){
  std::cout<<"NURSEROUTE_PEPPER is not set. Enter the same private secret each time you run NurseRoute.\n";
  promptedPepper=password("Pepper (at least 16 characters): ");
  env=promptedPepper.c_str();
 }
 if(std::string(env).size()<16){std::cerr<<"NURSEROUTE_PEPPER must be a secret of at least 16 characters.\n";return 1;}
 const char* configuredPath=std::getenv("NURSEROUTE_AUTH_FILE");
 std::string authPath=configuredPath&&*configuredPath?configuredPath:"nurse_route_accounts.dat";
 std::unique_ptr<AuthenticationSystem> auth;
 try{auth=std::make_unique<AuthenticationSystem>(env,authPath);}
 catch(const std::exception& e){std::cerr<<"Authentication store error: "<<e.what()<<'\n';return 1;}
 HospitalSystem system;bool logged=false;
 for(;;){
  if(!logged){
   std::cout<<"\nNurseRoute: 1 Register  2 Login  0 Exit\n";
   int c=number<int>("> ");if(c==0)return 0;
   if(c!=1&&c!=2){std::cout<<"Unknown option\n";continue;}
   auto user=line("Username: ");auto pass=password();
   if(c==1)result(auth->registerUser(user,pass));
   else{
    logged=auth->loginUser(user,pass);
    if(logged)std::cout<<"Login successful\n";
    else if(!auth->lastError().empty())std::cout<<"Authentication error: "<<auth->lastError()<<'\n';
    else std::cout<<"Authentication failed\n";
   }
   continue;
  }
  std::cout<<"\nNURSE ROUTE: 1 Patients  2 Hospital map  3 Navigate  4 Waiting patients  5 Undo  6 Redo  7 Set nurse location  8 Logout  0 Exit\n";
  int c=number<int>("> ");if(c==0)return 0;
  if(c==1)patients(system);else if(c==2)mapMenu(system);else if(c==3)navigation(system);
  else if(c==4){auto p=system.next();if(p)std::cout<<"Next: "<<p->name<<" ("<<p->id<<") urgency "<<p->urgency<<" wait "<<p->wait<<'\n';else std::cout<<"No patients waiting\n";listPatients(system);}
  else if(c==5)std::cout<<(system.undo()?"Undone\n":"Nothing to undo\n");
  else if(c==6)std::cout<<(system.redo()?"Redone\n":"Nothing to redo\n");
  else if(c==7)result(system.setNurse(number<int>("Location ID: ")));
  else if(c==8)logged=false;else std::cout<<"Unknown option\n";
 }
}
