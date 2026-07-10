cmake_minimum_required(VERSION 3.13...3.27)

set(CMAKE_EXPORT_COMPILE_COMMANDS 1)

include(pico_sdk_import.cmake)

project(dmx_interface C CXX)

pico_sdk_init()

file(GLOB SRCS src/*.cpp src/*.h)
add_executable(dmx_interface
    ${SRCS}
)

file(GLOB PIO_SRCS src/*.pio)
pico_generate_pio_header(dmx_interface
    ${PIO_SRCS}
)

target_link_libraries(dmx_interface pico_stdlib hardware_pio hardware_dma)

pico_enable_stdio_usb(dmx_interface 1)
pico_enable_stdio_uart(dmx_interface 0)

pico_add_extra_outputs(dmx_interface)
