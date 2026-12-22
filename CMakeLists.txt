# SPDX-License-Identifier: GPL-3.0-or-later
# UnknownDevicesNG - build with Visual Studio 2019/2022 (CMake) or MinGW-w64
#
#   cmake -B build -A x64      (or -A Win32 for 32 bit)
#   cmake --build build --config Release
cmake_minimum_required(VERSION 3.16)
project(UnknownDevicesNG VERSION 2.2.4 LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
add_executable(UnknownDevicesNG WIN32 ${SOURCES} res/app.rc)
target_compile_definitions(UnknownDevicesNG PRIVATE UNICODE _UNICODE _CRT_SECURE_NO_WARNINGS)
target_link_libraries(UnknownDevicesNG PRIVATE setupapi cfgmgr32 comctl32 comdlg32 shell32 ole32 oleaut32 uuid uxtheme urlmon)

if(MSVC)
    target_compile_options(UnknownDevicesNG PRIVATE /utf-8 /W4 /permissive-)
    # the manifest is part of res/app.rc
    target_link_options(UnknownDevicesNG PRIVATE /MANIFEST:NO)
    set_property(TARGET UnknownDevicesNG PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
else()
    target_compile_options(UnknownDevicesNG PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers)
    target_link_options(UnknownDevicesNG PRIVATE -municode -static -static-libgcc -static-libstdc++)
endif()
