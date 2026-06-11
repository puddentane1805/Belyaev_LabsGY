@echo off
setlocal
cd /d "%~dp0"

if exist build rmdir /s /q build

if "%VCPKG_ROOT%"=="" (
    set VCPKG_ROOT=C:\vcpkg
)

echo Using vcpkg from: %VCPKG_ROOT%

mkdir build
cd build

:: Добавлен флаг -A x64 для жесткого указания 64битной архитектуры
cmake -DCMAKE_TOOLCHAIN_FILE="%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake" -A x64 -DCMAKE_BUILD_TYPE=Release ..
if errorlevel 1 (
    echo.
    echo Configuration failed. Make sure Git, CMake and OpenCV via vcpkg are available.
    pause
    exit /b 1
)

echo.
echo Building...
cmake --build . --config Release
if errorlevel 1 (
    echo.
    echo Build failed.
    pause
    exit /b 1
)

echo.
echo Done!
echo EXE location: %cd%\Release\PedestrianDetectorCpp.exe
pause