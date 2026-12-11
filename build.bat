@echo off
REM ControlMouse v2 - one-click build for Windows.
REM Auto-detects the compiler, in this order:
REM   1. cl.exe  (MSVC, Visual Studio Build Tools / VS 2019 / 2022)
REM   2. g++.exe (MinGW-w64, e.g. MSYS2)
REM   3. clang++.exe (LLVM)
REM No Visual Studio 2019 full IDE is needed. Just run:  build.bat
setlocal

where cl.exe >nul 2>&1
if %ERRORLEVEL%==0 (
    echo [build] Using MSVC cl.exe
    cl.exe /nologo /EHsc /std:c++17 /W4 /Fe:controlMouse.exe controlMouse.cpp user32.lib
    goto :done
)

where g++.exe >nul 2>&1
if %ERRORLEVEL%==0 (
    echo [build] Using MinGW g++.exe
    g++.exe -std=c++17 -O2 -Wall -Wextra -static -o controlMouse.exe controlMouse.cpp
    goto :done
)

where clang++.exe >nul 2>&1
if %ERRORLEVEL%==0 (
    echo [build] Using clang++.exe
    clang++.exe -std=c++17 -O2 -Wall -Wextra -o controlMouse.exe controlMouse.cpp
    goto :done
)

echo [build] ERROR: no compiler found.
echo   Install one of these, then run build.bat again:
echo     - Visual Studio Build Tools (C++ build tools, free, no full VS needed)
echo       https://visualstudio.microsoft.com/downloads/#build-tools-for-visual-studio-2022
echo     - MinGW-w64 via MSYS2:  pacman -S mingw-w64-x86_64-gcc
echo       https://www.msys2.org/
echo     - LLVM Clang for Windows: https://github.com/llvm/llvm-project/releases
exit /b 1

:done
if exist controlMouse.exe (
    echo [build] OK: controlMouse.exe
    echo [build] Run it with:  controlMouse.exe
) else (
    echo [build] FAILED: controlMouse.exe was not produced. See the compiler output above.
    exit /b 1
)
