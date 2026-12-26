#pragma once

#include <cstdint>

#include "hal/i_gpio.hpp"
#include "stm32l4xx_hal.h"

namespace bsp {

class Stm32Gpio final : public hal::IGpio {
public:
    Stm32Gpio(GPIO_TypeDef* port, uint16_t pin);

    void write(bool high) override;
    bool read() const override;
    void toggle() override;

private:
    GPIO_TypeDef* port_;
    uint16_t pin_;
};

}  // namespace bsp