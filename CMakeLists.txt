cmake_minimum_required(VERSION 3.20)

project(UsbStorageControl VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(UsbStorageControl STATIC
    src/UsbStorageControl/DeviceEnumerator.cpp
    src/UsbStorageControl/DriverStatus.cpp
    src/UsbStorageControl/DriverPackage.cpp
    src/UsbStorageControl/PolicyStore.cpp
)

target_include_directories(UsbStorageControl
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_definitions(UsbStorageControl
    PRIVATE
        UNICODE
        _UNICODE
        WIN32_LEAN_AND_MEAN
        NOMINMAX
)

target_link_libraries(UsbStorageControl
    PUBLIC
        advapi32
        cfgmgr32
        setupapi
)

add_executable(UsbStorageControlCli
    tools/UsbStorageControlCli/main.cpp
)

target_compile_definitions(UsbStorageControlCli
    PRIVATE
        UNICODE
        _UNICODE
        WIN32_LEAN_AND_MEAN
        NOMINMAX
)

target_link_libraries(UsbStorageControlCli
    PRIVATE
        UsbStorageControl
)
