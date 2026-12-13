@echo off
set VCVARS="C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if exist %VCVARS% call %VCVARS% >nul
cl /nologo /W3 billwise.c
if errorlevel 1 (
  echo MSVC build failed. With MinGW/gcc, run: gcc billwise.c -o billwise
  exit /b 1
)
echo Built billwise.exe - run it with: billwise.exe
