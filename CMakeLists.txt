cmake_minimum_required(VERSION 3.13)
include($ENV{PICO_SDK_PATH}/external/pico_sdk_import.cmake)

project(acorn C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

add_executable(acorn src/main.cpp src/usb.cpp src/usb_descriptors.c)
target_link_libraries(acorn pico_stdlib)
pico_add_extra_outputs(acorn)

target_include_directories(acorn PRIVATE
    src/
)

target_link_libraries(acorn
    pico_stdlib
    tinyusb_device   
    tinyusb_board    
    hardware_adc
    hardware_dma
    hardware_watchdog
)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)