#include "HospitalSystem.h"
#include <algorithm>
#include <cmath>
#include <limits>

bool LocationTree::insert(std::unique_ptr<Node>& n,int id) { if(!n){n=std::make_unique<Node>(id);return true;} if(id==n->id)return false; return insert(id<n->id?n->left:n->right,id); }
bool LocationTree::remove(std::unique_ptr<Node>& n,int id) { if(!n)return false; if(id<n->id)return remove(n->left,id); if(id>n->id)return remove(n->right,id); if(!n->left)n=std::move(n->right); else if(!n->right)n=std::move(n->left); else { Node* s=n->right.get(); while(s->left)s=s->left.get(); n->id=s->id; remove(n->right,s->id); } return true; }
bool LocationTree::search(int id) const { auto* n=root.get(); while(n){if(n->id==id)return true;n=id<n->id?n->left.get():n->right.get();}return false; }
Route HospitalGraph::findFastestRoute(int start,int end) const {
    Route r; if(!locations.count(start)||!locations.count(end))return r;
    std::map<int,double> d; std::map<int,int> prev; for(const auto& [id,l]:locations){(void)l;d[id]=std::numeric_limits<double>::infinity();}
    using Item=std::pair<double,int>; std::priority_queue<Item,std::vector<Item>,std::greater<Item>> q; d[start]=0;q.push({0,start});
    while(!q.empty()){auto [dist,u]=q.top();q.pop();if(dist>d[u])continue;if(u==end)break;auto it=edges.find(u);if(it==edges.end())continue;for(auto [v,w]:it->second)if(dist+w<d[v]){d[v]=dist+w;prev[v]=u;q.push({d[v],v});}}
    if(!std::isfinite(d[end]))return r;
    r.found=true;r.cost=d[end]; for(int x=end;;x=prev.at(x)){r.path.push_back(x);if(x==start)break;}std::reverse(r.path.begin(),r.path.end());return r;
}
bool PatientQueue::Compare::operator()(const Patient& a,const Patient& b) const { if(a.urgency!=b.urgency)return a.urgency<b.urgency;if(a.wait!=b.wait)return a.wait<b.wait;return a.id>b.id; }
void PatientQueue::rebuild(const std::map<int,Patient>& p){queue={};for(const auto& [id,x]:p){(void)id;if(x.needs)queue.push(x);}}
void ActionHistory::record(std::function<void()> u,std::function<void()> r){undoStack.push({std::move(u),std::move(r)});redoStack={};}
bool ActionHistory::undo(){if(undoStack.empty())return false;auto a=undoStack.top();undoStack.pop();a.undo();redoStack.push(a);return true;}
bool ActionHistory::redo(){if(redoStack.empty())return false;auto a=redoStack.top();redoStack.pop();a.redo();undoStack.push(a);return true;}
void HospitalSystem::restore(const State& s){state=s;tree.clear();for(auto& [id,l]:state.graph.locations){(void)l;tree.insert(id);}queue.rebuild(state.patients);}
void HospitalSystem::record(const State& before){State after=state;restore(after);history.record([this,before]{restore(before);},[this,after]{restore(after);});}
std::string HospitalSystem::addLocation(Location l){if(hasLocation(l.id))return "Duplicate location ID";if(l.id<0||l.name.empty()||!std::isfinite(l.x)||!std::isfinite(l.y))return "Invalid location";auto b=state;state.graph.locations[l.id]=l;record(b);return {};}
std::string HospitalSystem::editLocation(Location l){if(!hasLocation(l.id))return "Location not found";if(l.name.empty()||!std::isfinite(l.x)||!std::isfinite(l.y))return "Invalid location";auto b=state;state.graph.locations[l.id]=l;record(b);return {};}
std::string HospitalSystem::removeLocation(int id){if(!hasLocation(id))return "Location not found";if(state.nurse==id)return "Location is used by nurse";for(auto& [i,p]:state.patients){(void)i;if(p.room==id)return "Location is used by patient";}if(!state.graph.edges[id].empty())return "Remove connections first";auto b=state;state.graph.edges.erase(id);state.graph.locations.erase(id);record(b);return {};}
std::string HospitalSystem::connection(int a,int b,double cost,bool remove){if(!hasLocation(a)||!hasLocation(b))return "Location not found";if(a==b)return "Self-connections are not allowed";bool exists=state.graph.edges[a].count(b)>0;if(remove&&!exists)return "Connection not found";if(!remove&&exists)return "Duplicate connection";if(!remove&&(!std::isfinite(cost)||cost<0))return "Invalid cost";auto old=state;if(remove){state.graph.edges[a].erase(b);state.graph.edges[b].erase(a);}else{state.graph.edges[a][b]=cost;state.graph.edges[b][a]=cost;}record(old);return {};}
std::string HospitalSystem::setNurse(int id){if(!hasLocation(id))return "Location not found";auto b=state;state.nurse=id;record(b);return {};}
std::string HospitalSystem::addPatient(Patient p){if(state.patients.count(p.id))return "Duplicate patient ID";if(p.id<0||p.name.empty()||p.urgency<1||p.urgency>5||p.wait<0)return "Invalid patient";if(!hasLocation(p.room))return "Location not found";auto b=state;state.patients[p.id]=p;record(b);return {};}
std::string HospitalSystem::editPatient(Patient p){if(!state.patients.count(p.id))return "Patient not found";if(p.name.empty()||p.urgency<1||p.urgency>5||p.wait<0)return "Invalid patient";if(!hasLocation(p.room))return "Location not found";auto b=state;state.patients[p.id]=p;record(b);return {};}
std::string HospitalSystem::removePatient(int id){if(!state.patients.count(id))return "Patient not found";auto b=state;state.patients.erase(id);record(b);return {};}
std::string HospitalSystem::request(int id,bool needs){auto it=state.patients.find(id);if(it==state.patients.end())return "Patient not found";if(it->second.needs==needs)return needs?"Already requesting assistance":"Patient is not waiting";auto b=state;it->second.needs=needs;record(b);return {};}
std::string HospitalSystem::advance(int minutes){if(minutes<0)return "Invalid time";for(auto& [id,p]:state.patients){(void)id;if(p.needs&&p.wait>std::numeric_limits<int>::max()-minutes)return "Waiting time overflow";}auto b=state;for(auto& [id,p]:state.patients){(void)id;if(p.needs)p.wait+=minutes;}record(b);return {};}
Route HospitalSystem::route() const {auto p=next();if(!p||!tree.search(p->room)||!tree.search(state.nurse))return {};return state.graph.findFastestRoute(state.nurse,p->room);}
std::string HospitalSystem::assistNext(){auto p=next();if(!p)return "No patients waiting";auto r=route();if(!r.found)return "No route to highest-priority patient";int id=p->id,room=p->room;auto b=state;state.patients[id].needs=false;state.nurse=room;record(b);return {};}
