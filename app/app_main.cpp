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

    uint8_t internal_status_raw = 0;
    volatile hal::BusStatus status_read = imu.readInternalStatus(internal_status_raw);
    volatile uint8_t internal_status = internal_status_raw;

    const bool imu_ok = (init_status == hal::BusStatus::Ok) &&
                        (status_read == hal::BusStatus::Ok) &&
                        ((internal_status & 0x0FU) == 0x01U);

    // Slow blink (500 ms) = 8 KB config verified (init_ok); fast blink (100 ms) = init failed
    const uint32_t blink_ms = imu_ok ? 500U : 100U;

    for (;;) {
        HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_8);
        osDelay(blink_ms);
    }
}