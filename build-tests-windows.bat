@echo off
setlocal
where g++ >nul 2>nul
if errorlevel 1 exit /b 1
g++ -std=c++17 -O2 -Wall -Wextra -o NurseRouteTests.exe tests.cpp HospitalSystem.cpp AuthenticationSystem.cpp -lbcrypt
if errorlevel 1 exit /b 1
NurseRouteTests.exe
