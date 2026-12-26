#include "app_main.h"

#include <cstdint>

#include "cmsis_os2.h"
#include "stm32_gpio.hpp"
#include "stm32l4xx_hal.h"

namespace {

struct DebouncedButton {
    static constexpr uint8_t kThreshold = 3;  // 3 * 10 ms = 30 ms stable debounce

    bool pressed = false;
    uint8_t counter = 0;

    // Returns true once per debounced press event
    bool update(bool raw_pressed) {
        if (raw_pressed == pressed) {
            counter = 0;
            return false;
        }

        if (++counter >= kThreshold) {
            pressed = raw_pressed;
            counter = 0;
            return pressed;
        }

        return false;
    }
};

}  // namespace

void app_main(void) {
    bsp::Stm32Gpio imu_cs(GPIOA, GPIO_PIN_9);
    bsp::Stm32Gpio v_sync(GPIOB, GPIO_PIN_4);
    bsp::Stm32Gpio status_led(GPIOA, GPIO_PIN_8);
    bsp::Stm32Gpio sw3_pin(GPIOC, GPIO_PIN_2);
    bsp::Stm32Gpio sw4_pin(GPIOC, GPIO_PIN_3);
    bsp::Stm32Gpio pwr_status_pin(GPIOB, GPIO_PIN_0);

    imu_cs.write(true);
    v_sync.write(false);
    status_led.write(false);

    DebouncedButton sw3{};
    DebouncedButton sw4{};

    volatile uint32_t sw3_presses = 0;
    volatile uint32_t sw4_presses = 0;
    volatile bool sw3_held = false;
    volatile bool sw4_held = false;
    volatile bool usb_power_active = false;

    bool led_latched = false;
    uint32_t chord_ticks = 0;

    for (;;) {
        // SW3 and SW4 are active-low with external 10k pull-ups
        const bool sw3_edge = sw3.update(!sw3_pin.read());
        const bool sw4_edge = sw4.update(!sw4_pin.read());

        if (sw3_edge) {
            ++sw3_presses;
            led_latched = true;
        }
        if (sw4_edge) {
            ++sw4_presses;
            led_latched = false;
        }

        sw3_held = sw3.pressed;
        sw4_held = sw4.pressed;
        usb_power_active = pwr_status_pin.read();

        if (sw3.pressed && sw4.pressed) {
            if (++chord_ticks >= 10U) {
                chord_ticks = 0;
                status_led.toggle();
            }
        } else {
            chord_ticks = 0;
            status_led.write(led_latched);
        }

        osDelay(10);
    }
}