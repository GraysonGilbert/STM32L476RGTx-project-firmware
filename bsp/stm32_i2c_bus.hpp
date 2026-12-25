#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "hal/i_i2c_bus.hpp"
#include "stm32l4xx_hal.h"

namespace bsp {

class Stm32I2cBus final : public hal::II2cBus {
public:
    explicit Stm32I2cBus(I2C_HandleTypeDef* hi2c, uint32_t timeout_ms = 100);
    ~Stm32I2cBus() override;

    Stm32I2cBus(const Stm32I2cBus&) = delete;
    Stm32I2cBus& operator=(const Stm32I2cBus&) = delete;
    Stm32I2cBus(Stm32I2cBus&&) = delete;
    Stm32I2cBus& operator=(Stm32I2cBus&&) = delete;

    hal::BusStatus probe(uint8_t dev_addr_7bit) override;

    hal::BusStatus writeMemBlocking(uint8_t dev_addr_7bit,
                                    uint8_t mem_addr,
                                    std::span<const uint8_t> data) override;

    hal::BusStatus readMemBlocking(uint8_t dev_addr_7bit,
                                   uint8_t mem_addr,
                                   std::span<uint8_t> data) override;

    hal::BusStatus writeMemAsync(uint8_t dev_addr_7bit,
                                 uint8_t mem_addr,
                                 std::span<const uint8_t> data,
                                 hal::TransferCallback cb) override;

    static void dispatchIsrCallback(I2C_HandleTypeDef* hi2c, hal::BusStatus status);

private:
    static constexpr size_t kMaxInstances = 3;  // STM32L476 has I2C1, I2C2, I2C3
    static std::array<Stm32I2cBus*, kMaxInstances> instances_;

    static hal::BusStatus mapHalStatus(HAL_StatusTypeDef status);
    static uint16_t toHalAddress(uint8_t dev_addr_7bit);

    void onTransferComplete(hal::BusStatus status);

    I2C_HandleTypeDef* hi2c_;
    uint32_t timeout_ms_;
    hal::TransferCallback pending_cb_{};
    volatile bool async_busy_ = false;
};

}  // namespace bsp