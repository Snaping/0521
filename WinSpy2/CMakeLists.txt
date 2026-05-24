cmake_minimum_required(VERSION 3.10)
project(WinSpy CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(WinSpy WIN32
    WinSpy.cpp
)

target_link_libraries(WinSpy PRIVATE
    user32
    comctl32
)

if(MSVC)
    target_compile_options(WinSpy PRIVATE /W3)
endif()
