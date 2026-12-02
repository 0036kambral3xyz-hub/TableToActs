cmake_minimum_required(VERSION 3.28)

project("TableToActs")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(TableToActs 
    "src/Main.cpp"
)

add_subdirectory(
    "lib/Papers"
)

target_include_directories(TableToActs PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/lib/SDL3/include"
)

target_link_libraries(TableToActs PRIVATE
    Papers
    "${CMAKE_CURRENT_SOURCE_DIR}/lib/SDL3/lib/libSDL3.dll.a"
)

if(WIN32)
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static -static-libgcc -static-libstdc++")
endif()