#pragma once

#include <cstdint>
#include <span>

#include "hal/i_spi_bus.hpp"
#include "stm32l4xx_hal.h"

namespace bsp {

class Stm32SpiBus final : public hal::ISpiBus {
public:
    Stm32SpiBus(SPI_HandleTypeDef* hspi,
                GPIO_TypeDef* cs_port,
                uint16_t cs_pin,
                uint32_t timeout_ms = 100);

    hal::BusStatus transferBlocking(std::span<const uint8_t> tx,
                                    std::span<uint8_t> rx) override;

private:
    static hal::BusStatus mapHalStatus(HAL_StatusTypeDef status);

    SPI_HandleTypeDef* hspi_;
    GPIO_TypeDef* cs_port_;
    uint16_t cs_pin_;
    uint32_t timeout_ms_;
};

}  // namespace bsp