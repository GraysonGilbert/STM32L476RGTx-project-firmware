#include "app_main.h"

#include <cstdint>

#include "bmi270.hpp"
#include "cmsis_os2.h"
#include "stm32_delay.hpp"
#include "stm32_spi_bus.hpp"
#include "stm32l4xx_hal.h"

extern "C" SPI_HandleTypeDef hspi1;

void app_main(void) {
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_9, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET);

    bsp::Stm32SpiBus imu_spi(&hspi1, GPIOA, GPIO_PIN_9);
    bsp::Stm32Delay delay;
    drivers::Bmi270 imu(imu_spi, delay);

    volatile hal::BusStatus init_status = imu.init();
    volatile hal::BusStatus cfg_status =
        (init_status == hal::BusStatus::Ok) ? imu.configure() : init_status;

    if (cfg_status != hal::BusStatus::Ok) {
        // Fast blink (100 ms) indicates init() or configure() failed
        for (;;) {
            HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_8);
            osDelay(100);
        }
    }

    drivers::Bmi270::Sample sample{};
    volatile uint32_t sample_count = 0;
    uint32_t blink_ticks = 0;

    for (;;) {
        volatile hal::BusStatus read_status = imu.readSample(sample);
        ++sample_count;  // Set breakpoint here to inspect live readings

        if (read_status == hal::BusStatus::Ok && ++blink_ticks >= 10U) {
            blink_ticks = 0;
            HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_8);
        }

        osDelay(50);
    }
}