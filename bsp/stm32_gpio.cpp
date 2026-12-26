#include "stm32_gpio.hpp"

namespace bsp {

Stm32Gpio::Stm32Gpio(GPIO_TypeDef* port, uint16_t pin)
    : port_(port), pin_(pin) {}

void Stm32Gpio::write(bool high) {
    if (port_ == nullptr) {
        return;
    }
    HAL_GPIO_WritePin(port_, pin_, high ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

bool Stm32Gpio::read() const {
    if (port_ == nullptr) {
        return false;
    }
    return HAL_GPIO_ReadPin(port_, pin_) == GPIO_PIN_SET;
}

void Stm32Gpio::toggle() {
    if (port_ == nullptr) {
        return;
    }
    HAL_GPIO_TogglePin(port_, pin_);
}

}  // namespace bsp