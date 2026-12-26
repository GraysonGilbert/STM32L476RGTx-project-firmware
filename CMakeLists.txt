cmake_minimum_required(VERSION 3.22)

# Project name + languages (ASM is required for startup_stm32l476xx.s)
project(project_firmware LANGUAGES C CXX ASM)

# Language standards (CubeMX's generated CMake requires C11 or higher)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Output executable (.elf) — name must match ${CMAKE_PROJECT_NAME}
set(CMAKE_EXECUTABLE_SUFFIX ".elf")
add_executable(${CMAKE_PROJECT_NAME})

# External repos (embedded-hal-drivers, and later led-graphics)
include(cmake/dependencies.cmake)

# Pull in everything CubeMX generated (HAL, FreeRTOS, Core/, startup)
add_subdirectory(bsp/cubemx/cmake/stm32cubemx)

# Your own code & headers (start empty, add files as you write them)
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    app/app_main.cpp
    bsp/stm32_spi_bus.cpp
    bsp/stm32_delay.cpp
    bsp/stm32_i2c_bus.cpp
    bsp/stm32_gpio.cpp
)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/app
    ${CMAKE_CURRENT_SOURCE_DIR}/bsp
)

# Link hardware-agnostic driver interfaces
target_link_libraries(${CMAKE_PROJECT_NAME}
    hal::interfaces
    hal::bmi270
    hal::lp5868
)