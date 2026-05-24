cmake_minimum_required(VERSION 3.20)
project(NetSpeedTester CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SOURCES
    src/main.cpp
    src/MainWindow.cpp
    src/NetworkTester.cpp
    src/PingTester.cpp
    src/SpeedTester.cpp
    src/GaugeControl.cpp
    src/WaveformControl.cpp
    src/HistoryManager.cpp
    src/resource.rc
)

set(HEADERS
    src/MainWindow.h
    src/NetworkTester.h
    src/PingTester.h
    src/SpeedTester.h
    src/GaugeControl.h
    src/WaveformControl.h
    src/HistoryManager.h
    src/Common.h
)

add_executable(NetSpeedTester WIN32 ${SOURCES} ${HEADERS})

target_link_libraries(NetSpeedTester PRIVATE
    ws2_32
    gdi32
    user32
    comctl32
)

target_compile_definitions(NetSpeedTester PRIVATE
    UNICODE
    _UNICODE
    WIN32_LEAN_AND_MEAN
)
