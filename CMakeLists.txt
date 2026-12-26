cmake_minimum_required(VERSION 3.20)
project(BatteryInfo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(BatteryInfo WIN32
    src/main.cpp
    src/battery_info.cpp
    src/i18n.cpp
    src/renderer.cpp
    res/app.rc
)

target_include_directories(BatteryInfo PRIVATE src)

target_compile_definitions(BatteryInfo PRIVATE
    UNICODE
    _UNICODE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    _WIN32_WINNT=0x0A00
)

if(MSVC)
    set_property(TARGET BatteryInfo PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    target_compile_options(BatteryInfo PRIVATE
        /utf-8
        /W4
        /EHsc
        $<$<CONFIG:Release>:/O1 /Os /GL /Gw /Gy>
    )
    target_link_options(BatteryInfo PRIVATE
        /MANIFEST:NO
        /SUBSYSTEM:WINDOWS
        $<$<CONFIG:Release>:/LTCG /OPT:REF /OPT:ICF>
    )
endif()

target_link_libraries(BatteryInfo PRIVATE
    setupapi
    powrprof
    dwmapi
    user32
    gdi32
    advapi32
)
