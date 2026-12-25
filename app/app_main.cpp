#include "app_main.h"

#include <array>
#include <cstddef>
#include <cstdint>

#include "cmsis_os2.h"
#include "stm32_i2c_bus.hpp"
#include "stm32l4xx_hal.h"

extern "C" I2C_HandleTypeDef hi2c1;
extern "C" I2C_HandleTypeDef hi2c2;

namespace {

constexpr size_t kMaxFound = 16;

size_t scanBus(hal::II2cBus& bus, std::array<uint8_t, kMaxFound>& found) {
    found.fill(0);
    size_t count = 0;

    for (uint8_t addr = 0x08U; addr <= 0x77U; ++addr) {
        if (bus.probe(addr) == hal::BusStatus::Ok) {
            if (count < found.size()) {
                found[count] = addr;
            }
            ++count;
        }
    }

    return count;
}

bool containsRange(const std::array<uint8_t, kMaxFound>& found,
                   size_t count,
                   uint8_t first,
                   uint8_t last) {
    const size_t limit = (count < found.size()) ? count : found.size();
    for (uint8_t expected = first; expected <= last; ++expected) {
        bool present = false;
        for (size_t i = 0; i < limit; ++i) {
            if (found[i] == expected) {
                present = true;
                break;
            }
        }
        if (!present) {
            return false;
        }
    }
    return true;
}

}  // namespace

void app_main(void) {
    // Keep IMU CSB high and V_SYNC / STATUS_LED low while scanning I2C
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_9, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_4, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET);

    osDelay(10);

    bsp::Stm32I2cBus i2c1(&hi2c1);
    bsp::Stm32I2cBus i2c2(&hi2c2);

    std::array<uint8_t, kMaxFound> i2c1_found{};
    std::array<uint8_t, kMaxFound> i2c2_found{};

    volatile size_t i2c1_count = scanBus(i2c1, i2c1_found);
    volatile size_t i2c2_count = scanBus(i2c2, i2c2_found);

    const bool i2c1_ok = containsRange(i2c1_found, i2c1_count, 0x40U, 0x47U);
    const bool i2c2_ok = containsRange(i2c2_found, i2c2_count, 0x48U, 0x4FU);
    volatile bool all_chips_ok = i2c1_ok && i2c2_ok;

    // Slow blink (500 ms) = all 4 LP5868 chips ACKed; fast blink (100 ms) = check scan arrays
    const uint32_t blink_ms = all_chips_ok ? 500U : 100U;

    for (;;) {
        HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_8);
        osDelay(blink_ms);
    }
}