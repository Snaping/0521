cmake_minimum_required(VERSION 3.15)
project(EditMem CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(EditMem WIN32 main.cpp)
target_link_libraries(EditMem PRIVATE comctl32)

if(MSVC)
    target_compile_options(EditMem PRIVATE /W3 /utf-8)
else()
    target_compile_options(EditMem PRIVATE -Wall -finput-charset=UTF-8 -fexec-charset=UTF-8)
endif()
