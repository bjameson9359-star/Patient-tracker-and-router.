@echo off
setlocal
where g++ >nul 2>nul
if errorlevel 1 (
  echo Install a Windows MinGW-w64 C++ compiler and add its bin folder to PATH.
  exit /b 1
)
g++ -std=c++17 -O2 -Wall -Wextra -mwindows -o NurseRoute.exe main.cpp GuiApp.cpp HospitalSystem.cpp AuthenticationSystem.cpp -lbcrypt -lgdiplus -lcomdlg32
if errorlevel 1 exit /b 1
echo Built NurseRoute.exe
