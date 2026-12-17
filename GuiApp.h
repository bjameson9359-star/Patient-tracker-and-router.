#pragma once
#include "HospitalSystem.h"
#include "AuthenticationSystem.h"
#include <windows.h>
#include <gdiplus.h>
#include <map>
#include <memory>
#include <string>

class HospitalMapView {
    HospitalSystem* system=nullptr;
    HWND hwnd=nullptr;
    int floor=1, selected=-1, dragging=-1;
    POINT dragOffset{};
    Route route;
    std::map<int,std::wstring> backgrounds;
    bool showBackground=true;
    ULONG_PTR gdiplusToken=0;
    static LRESULT CALLBACK Proc(HWND,UINT,WPARAM,LPARAM);
    LRESULT handle(UINT,WPARAM,LPARAM);
    POINT toScreen(double x,double y) const;
    void fromScreen(int sx,int sy,double& x,double& y) const;
    int hitTest(int x,int y) const;
    void paint(HDC dc);
public:
    HospitalMapView(); ~HospitalMapView();
    bool create(HWND parent,HospitalSystem* s,int id);
    HWND window() const{return hwnd;}
    void setFloor(int f){floor=f;InvalidateRect(hwnd,nullptr,TRUE);} int getFloor()const{return floor;}
    int selection()const{return selected;}
    void setRoute(Route r){route=std::move(r);InvalidateRect(hwnd,nullptr,TRUE);} void clearRoute(){route={};InvalidateRect(hwnd,nullptr,TRUE);}
    void refresh(){InvalidateRect(hwnd,nullptr,TRUE);}
    void chooseBackground(HWND owner); void removeBackground(); void toggleBackground(){showBackground=!showBackground;refresh();}
};

class NurseRouteApp {
    HINSTANCE instance;
    HospitalSystem system;
    std::unique_ptr<AuthenticationSystem> auth;
    std::string currentUser;
    HWND mainWindow=nullptr;
    HospitalMapView map;
    HWND floorBox=nullptr,status=nullptr,nextLabel=nullptr;
    HWND locId=nullptr,locName=nullptr,locType=nullptr,locFloor=nullptr,locX=nullptr,locY=nullptr;
    HWND patientId=nullptr,patientName=nullptr,urgency=nullptr,wait=nullptr,room=nullptr;
    HWND connA=nullptr,connB=nullptr,connCost=nullptr;
    static LRESULT CALLBACK MainProc(HWND,UINT,WPARAM,LPARAM);
    LRESULT handleMain(UINT,WPARAM,LPARAM);
    bool loginWindow();
    void createControls(); void layout(); void refreshAll(); void setStatus(const std::string&);
    std::string text(HWND) const; int intText(HWND) const; double doubleText(HWND) const;
public:
    explicit NurseRouteApp(HINSTANCE h):instance(h){}
    int run();
};
