cmake_minimum_required(VERSION 3.28)

project("Papers")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_subdirectory("lib/AXP")

add_library(Papers "lib/miniz/miniz.c" "lib/miniz/miniz.h")

target_compile_features(Papers PUBLIC cxx_std_20)

target_link_libraries(Papers PUBLIC
    AXP
)

target_sources(Papers PUBLIC FILE_SET CXX_MODULES FILES 
    src/Main.cppm
    src/Document.cppm
    src/Table.cppm
    src/Date.cppm
)

set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)