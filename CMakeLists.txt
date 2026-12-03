cmake_minimum_required(VERSION 3.13)

set(PICO_BOARD pico2_w)
set(PICO_SDK_FETCH_FROM_GIT ON)
include(pico_sdk_import.cmake)
project(pico_inky_monitor C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
pico_sdk_init()

# Pobierz Pimoroni C++ z https://github.com/pimoroni/pimoroni-pico
# i wskaz katalog przez -DPIMORONI_PICO_PATH=...
set(PIMORONI_PICO_PATH "" CACHE PATH "Pimoroni Pico SDK directory")
if(NOT EXISTS "${PIMORONI_PICO_PATH}/drivers/uc8151/uc8151.cmake")
    message(FATAL_ERROR "Brakuje biblioteki Pimoroni. Ustaw PIMORONI_PICO_PATH na katalog pimoroni-pico")
endif()

include_directories("${PIMORONI_PICO_PATH}")
include("${PIMORONI_PICO_PATH}/common/pimoroni_bus.cmake")
include("${PIMORONI_PICO_PATH}/libraries/pico_graphics/pico_graphics.cmake")
include("${PIMORONI_PICO_PATH}/drivers/uc8151/uc8151.cmake")

add_executable(pico_inky_monitor
    main.cpp
    bme280.cpp
    pms5003.cpp
    inky_screen.cpp
)
target_link_libraries(pico_inky_monitor PRIVATE
    pico_stdlib hardware_i2c hardware_uart hardware_spi
    uc8151 pico_graphics
)
pico_enable_stdio_usb(pico_inky_monitor 1)
pico_enable_stdio_uart(pico_inky_monitor 0)
pico_add_extra_outputs(pico_inky_monitor)
