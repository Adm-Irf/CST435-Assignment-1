@echo off
setlocal
cd /d "%~dp0.."
if not exist build mkdir build
where cl >nul 2>nul
if not errorlevel 1 goto compile
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto missing
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%i"
if not defined VSROOT goto missing
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
:compile
cl /nologo /O2 /EHsc /std:c++17 /W4 /openmp /Iinclude src\main.cpp src\kmeans.cpp /Fo:build\ /Fe:build\kmeans.exe
exit /b %errorlevel%
:missing
echo Install Visual Studio C++ Build Tools with the Desktop development with C++ workload.
exit /b 1
