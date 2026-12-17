@echo off
setlocal
if "%NURSEROUTE_PEPPER%"=="" (
  echo NURSEROUTE_PEPPER is not set.
  echo Set it to the same private secret of at least 16 characters before running NurseRoute.
  echo Example for this Command Prompt: set NURSEROUTE_PEPPER=your-private-secret-here
  exit /b 1
)
NurseRoute.exe
