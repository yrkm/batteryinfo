cmake_minimum_required(VERSION 3.20)
project(BatteryInfo VERSION 1.0.0 LANGUAGES CXX)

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
    APP_VER_MAJOR=${PROJECT_VERSION_MAJOR}
    APP_VER_MINOR=${PROJECT_VERSION_MINOR}
    APP_VER_PATCH=${PROJECT_VERSION_PATCH}
    APP_VER_BUILD=0
    APP_VER_STR="${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}.${PROJECT_VERSION_PATCH}.0"
)

if(MSVC)
    set_property(TARGET BatteryInfo PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    target_compile_options(BatteryInfo PRIVATE
        /utf-8
        /W4
        /WX
        /EHsc
        /GS
        /guard:cf
        $<$<CONFIG:Release>:/O1 /Os /GL /Gw /Gy>
    )
    target_link_options(BatteryInfo PRIVATE
        /MANIFEST:NO
        /SUBSYSTEM:WINDOWS
        /DYNAMICBASE
        /HIGHENTROPYVA
        /NXCOMPAT
        /GUARD:CF
        /CETCOMPAT
        /DELAYLOAD:setupapi.dll
        /DELAYLOAD:powrprof.dll
        /DELAYLOAD:dwmapi.dll
        $<$<CONFIG:Release>:/LTCG /OPT:REF /OPT:ICF>
    )
endif()

target_link_libraries(BatteryInfo PRIVATE
    setupapi
    powrprof
    dwmapi
    delayimp
    user32
    gdi32
    advapi32
)

enable_testing()
add_executable(BatteryInfoTests
    tests/test_main.cpp
    src/battery_info.cpp
    src/i18n.cpp
)
target_include_directories(BatteryInfoTests PRIVATE src)
target_compile_definitions(BatteryInfoTests PRIVATE
    UNICODE
    _UNICODE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    _WIN32_WINNT=0x0A00
)
if(MSVC)
    set_property(TARGET BatteryInfoTests PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    target_compile_options(BatteryInfoTests PRIVATE /utf-8 /W4 /WX /EHsc)
endif()
target_link_libraries(BatteryInfoTests PRIVATE setupapi powrprof advapi32)
add_test(NAME BatteryInfoUnitTests COMMAND BatteryInfoTests)
