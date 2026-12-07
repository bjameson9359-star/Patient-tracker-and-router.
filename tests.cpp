#include "HospitalSystem.h"
#include "AuthenticationSystem.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>
int main(){
 HospitalSystem s;assert(s.addLocation({1,"Station",0,0,1}).empty());assert(s.addLocation({2,"Elevator 1",1,0,1}).empty());assert(s.addLocation({3,"Elevator 2",1,0,2}).empty());assert(s.addLocation({4,"Room",2,0,2}).empty());assert(!s.addLocation({4,"Duplicate",0,0,1}).empty());assert(s.connection(1,2,1).empty());assert(s.connection(2,3,2).empty());assert(s.connection(3,4,3).empty());assert(!s.connection(1,2,1).empty());assert(!s.connection(1,3,-1).empty());assert(s.setNurse(1).empty());assert(s.addPatient({1,"A",5,3,4,true}).empty());assert(s.addPatient({2,"B",4,50,1,true}).empty());assert(s.next()->id==1);assert(s.route().found&&s.route().cost==6);assert(!s.removeLocation(4).empty());assert(s.assistNext().empty());assert(s.nurse()==4&&s.next()->id==2);assert(s.undo()&&s.nurse()==1&&s.next()->id==1);assert(s.redo()&&s.nurse()==4);assert(s.undo());assert(s.advance(1).empty());assert(!s.redo());assert(s.connection(2,3,0,true).empty());assert(!s.route().found);
 const auto stamp=std::chrono::steady_clock::now().time_since_epoch().count();
 const std::string authFile="nurse_route_auth_test_"+std::to_string(stamp)+".dat";
 {
  AuthenticationSystem a("a-long-private-pepper",authFile);assert(a.registerUser("user","GoodPassword1!").empty());assert(!a.registerUser("user","GoodPassword1!").empty());assert(!a.loginUser("user","wrong"));assert(!a.loginUser("user","wrong"));assert(!a.loginUser("user","wrong"));assert(!a.loginUser("user","GoodPassword1!"));
 }
 {
  std::ifstream saved(authFile,std::ios::binary);
  const std::string contents((std::istreambuf_iterator<char>(saved)),std::istreambuf_iterator<char>());
  assert(contents.find("GoodPassword1!")==std::string::npos);
 }
 {
  AuthenticationSystem a("a-long-private-pepper",authFile);assert(!a.loginUser("user","GoodPassword1!"));assert(a.unlockUser("user"));assert(a.loginUser("user","GoodPassword1!"));assert(!a.loginUser("unknown","anything"));
 }
 {
  AuthenticationSystem a("a-long-private-pepper",authFile);assert(a.loginUser("user","GoodPassword1!"));
 }
 std::remove(authFile.c_str());std::cout<<"All checks passed\n";
}
