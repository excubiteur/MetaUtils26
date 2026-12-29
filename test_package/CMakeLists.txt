cmake_minimum_required(VERSION 4.5)
project(Consumer LANGUAGES CXX)

# CMake fails to detect libstdc++ on some setups and then disables import std.
execute_process(
    COMMAND ${CMAKE_CXX_COMPILER} -print-file-name=libstdc++.modules.json
    OUTPUT_VARIABLE CMAKE_CXX_STDLIB_MODULES_JSON
    OUTPUT_STRIP_TRAILING_WHITESPACE)
set(CMAKE_CXX_COMPILER_IMPORT_STD_ERROR_MESSAGE "")

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES ON)
set(CMAKE_CXX_MODULE_STD ON)   # needs Ninja
if(NOT DEFINED CMAKE_POSITION_INDEPENDENT_CODE)
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
endif()
add_compile_options(-freflection)


find_package(MetaUtils26 CONFIG REQUIRED)
add_executable(consumer main.cpp)
target_link_libraries(consumer PRIVATE MetaUtils26::MetaUtils26)
