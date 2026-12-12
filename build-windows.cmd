@echo off
setlocal
cd /d "%~dp0"
where cmake >nul 2>nul
if errorlevel 1 (
  echo Install Visual Studio Build Tools with Desktop development with C++ and CMake.
  exit /b 1
)
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
if errorlevel 1 exit /b 1
cmake --build build --config Release
if errorlevel 1 exit /b 1
ctest --test-dir build -C Release --output-on-failure
if errorlevel 1 exit /b 1
if not exist dist mkdir dist
copy /y build\Release\Keyflow.exe dist\Keyflow.exe
echo Built dist\Keyflow.exe
