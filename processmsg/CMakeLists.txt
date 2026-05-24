cmake_minimum_required(VERSION 3.16)
project(ProcessMsgInjector LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_definitions(UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)

if(MSVC)
    add_compile_options(/W4 /permissive-)
endif()

add_library(hook_provider SHARED
    src/dll/hook_provider.cpp
    src/dll/hook_provider.rc
)

target_include_directories(hook_provider PRIVATE include)
target_link_libraries(hook_provider PRIVATE user32 kernel32)

add_executable(msg_injector WIN32
    src/app/main.cpp
    src/app/main_window.cpp
    src/app/injector.cpp
    src/app/process_list.cpp
    src/app/shared_memory.cpp
    src/app/monitor.cpp
    src/app/msg_editor_dialog.cpp
    src/app/resources.rc
)

target_include_directories(msg_injector PRIVATE include)
target_link_libraries(msg_injector PRIVATE user32 kernel32 gdi32 comctl32 psapi shell32)

add_dependencies(msg_injector hook_provider)

set_target_properties(hook_provider PROPERTIES OUTPUT_NAME "HookProvider")
