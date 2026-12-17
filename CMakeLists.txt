cmake_minimum_required(VERSION 3.20)
project(RobloxShade LANGUAGES CXX)

add_executable(RobloxShade WIN32 src/main.cpp)
target_compile_features(RobloxShade PRIVATE cxx_std_17)
target_compile_definitions(RobloxShade PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(RobloxShade PRIVATE user32 gdi32 msimg32)
