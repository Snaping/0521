cmake_minimum_required(VERSION 3.15)
project(SwitchVoice VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(SwitchVoice WIN32
    src/main.cpp
    src/pitch_shifter.cpp
    src/effects.cpp
    src/audio_engine.cpp
    src/gui.cpp
)

target_include_directories(SwitchVoice PRIVATE src)

target_compile_definitions(SwitchVoice PRIVATE
    UNICODE
    _UNICODE
    NOMINMAX
    WIN32_LEAN_AND_MEAN
    _CRT_SECURE_NO_WARNINGS
)

target_link_libraries(SwitchVoice PRIVATE
    ole32
    mmdevapi
    winmm
    comctl32
    gdi32
    user32
)

if(MSVC)
    target_compile_options(SwitchVoice PRIVATE /W3 /utf-8 /MP)
    target_link_options(SwitchVoice PRIVATE /SUBSYSTEM:WINDOWS)
endif()
