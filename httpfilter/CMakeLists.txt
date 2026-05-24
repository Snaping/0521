cmake_minimum_required(VERSION 3.15)
project(HttpFilter VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

if(MSVC)
    add_compile_options(/W4 /utf-8)
    add_definitions(-D_UNICODE -DUNICODE -DWIN32_LEAN_AND_MEAN -D_CRT_SECURE_NO_WARNINGS)
endif()

set(SOURCES
    src/main.cpp
    src/ProxyServer.cpp
    src/HttpClient.cpp
    src/HttpParser.cpp
    src/SystemProxy.cpp
    src/SslHandler.cpp
    src/HarExporter.cpp
    src/FilterRule.cpp
    src/MainWindow.cpp
    src/RequestList.cpp
    src/DetailView.cpp
    src/Resource.rc
)

set(HEADERS
    src/ProxyServer.h
    src/HttpClient.h
    src/HttpParser.h
    src/SystemProxy.h
    src/SslHandler.h
    src/HarExporter.h
    src/FilterRule.h
    src/MainWindow.h
    src/RequestList.h
    src/DetailView.h
    src/Common.h
)

add_executable(HttpFilter WIN32 ${SOURCES} ${HEADERS})

target_include_directories(HttpFilter PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

target_link_libraries(HttpFilter PRIVATE
    ws2_32
    wininet
    comctl32
    gdi32
    user32
    kernel32
    advapi32
    crypt32
)

set_target_properties(HttpFilter PROPERTIES
    WIN32_EXECUTABLE TRUE
    LINK_FLAGS "/SUBSYSTEM:WINDOWS"
)
