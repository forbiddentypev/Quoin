cmake_minimum_required(VERSION 3.21)

project(Quoin VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(QuoinWarningsAsErrors "Treat compiler warnings as errors" OFF)

if(MSVC)
    set(QuoinCompileOptions /W4 /permissive- /utf-8)
    if(QuoinWarningsAsErrors)
        list(APPEND QuoinCompileOptions /WX)
    endif()
else()
    set(QuoinCompileOptions -Wall -Wextra -Wpedantic -Wshadow)
    if(QuoinWarningsAsErrors)
        list(APPEND QuoinCompileOptions -Werror)
    endif()
endif()

option(QuoinBuildInterface "Build the editor window (needs SDL3 and Dear ImGui)" OFF)

enable_testing()

add_subdirectory(Code)
add_subdirectory(Sandbox)
