cmake_minimum_required(VERSION 3.10)
project(LocalProxy CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)

set(SOURCES
    src/main.cpp
    src/common.cpp
    src/logger.cpp
    src/auth.cpp
    src/filter.cpp
    src/traffic.cpp
    src/socks5.cpp
    src/httpproxy.cpp
    src/proxy_server.cpp
    src/gui.cpp
)

set(HEADERS
    include/common.h
    include/logger.h
    include/auth.h
    include/filter.h
    include/traffic.h
    include/socks5.h
    include/httpproxy.h
    include/proxy_server.h
    include/gui.h
)

add_executable(LocalProxy WIN32 ${SOURCES} ${HEADERS})

target_link_libraries(LocalProxy 
    ws2_32
    gdi32
    user32
    comctl32
)

set_target_properties(LocalProxy PROPERTIES
    OUTPUT_NAME "LocalProxy"
)

if(MSVC)
    target_compile_options(LocalProxy PRIVATE /W4)
else()
    target_compile_options(LocalProxy PRIVATE -Wall -Wextra)
endif()
