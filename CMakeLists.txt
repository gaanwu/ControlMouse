# ControlMouse v2 - CMake build (general Windows build)
# Works with any of these, no Visual Studio 2019 full IDE required:
#   - MSVC (Visual Studio Build Tools / VS 2019 / 2022)
#   - MinGW-w64 g++  (e.g. from MSYS2, or the C/C++ extension's compiler)
#   - Clang (LLVM)
#
# Build:
#   cmake -S . -B build
#   cmake --build build --config Release
#   .\build\Release\controlMouse.exe   (MSVC, multi-config)
#   .\build\controlMouse.exe           (MinGW / Clang, single-config)
cmake_minimum_required(VERSION 3.15)
project(ControlMouse CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(controlMouse controlMouse.cpp)

# GetTickCount64 / GetLastInputInfo need Windows Vista+ APIs.
target_compile_definitions(controlMouse PRIVATE
    WINVER=0x0601
    _WIN32_WINNT=0x0601
)

if(MSVC)
    target_compile_options(controlMouse PRIVATE /W4 /EHsc)
else()
    target_compile_options(controlMouse PRIVATE -Wall -Wextra -O2)
endif()
