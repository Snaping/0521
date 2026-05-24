cmake_minimum_required(VERSION 3.15)
project(LanChat)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(LanChat WIN32
    src/main.cpp
    src/MainWindow.cpp
    src/NetworkManager.cpp
    src/UserManager.cpp
    src/MessageManager.cpp
    src/FileTransfer.cpp
    src/Resource.rc
)

target_link_libraries(LanChat PRIVATE
    ws2_32
    gdi32
    user32
    comctl32
    iphlpapi
)

target_include_directories(LanChat PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_definitions(LanChat PRIVATE
    UNICODE
    _UNICODE
)
