cmake_minimum_required(VERSION 3.28)

project("Papers")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_subdirectory("lib/ACTL")

add_library(AXP)

target_compile_features(AXP PUBLIC cxx_std_20)

target_link_libraries(AXP PUBLIC
    ACTL
)

target_sources(AXP PUBLIC FILE_SET CXX_MODULES FILES 
    src/Defines.cppm
    src/Tag.cppm
    src/Parsing.cppm
    src/Main.cppm
)

set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)