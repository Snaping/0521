cmake_minimum_required(VERSION 3.15)
project(SystemMonitor LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(SystemMonitor WIN32
    src/main.cpp
    src/PerformanceMonitor.cpp
    src/GPUMonitor.cpp
    src/FloatingWindow.cpp
    src/resource.rc
)

target_include_directories(SystemMonitor PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(SystemMonitor PRIVATE
    pdh
    dxgi
    d3d11
    gdi32
    user32
    comctl32
)

target_compile_definitions(SystemMonitor PRIVATE
    UNICODE
    _UNICODE
)

target_compile_options(SystemMonitor PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/utf-8>
)
