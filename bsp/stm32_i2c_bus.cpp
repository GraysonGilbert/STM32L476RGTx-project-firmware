#include "stm32_i2c_bus.hpp"

#include <limits>

namespace bsp {

std::array<Stm32I2cBus*, Stm32I2cBus::kMaxInstances> Stm32I2cBus::instances_{};

Stm32I2cBus::Stm32I2cBus(I2C_HandleTypeDef* hi2c, uint32_t timeout_ms)
    : hi2c_(hi2c), timeout_ms_(timeout_ms) {
    if (hi2c_ != nullptr) {
        for (auto*& slot : instances_) {
            if (slot == nullptr) {
                slot = this;
                break;
            }
        }
    }
}

Stm32I2cBus::~Stm32I2cBus() {
    for (auto*& slot : instances_) {
        if (slot == this) {
            slot = nullptr;
            break;
        }
    }
}

hal::BusStatus Stm32I2cBus::probe(uint8_t dev_addr_7bit) {
    if (hi2c_ == nullptr || dev_addr_7bit > 0x7FU) {
        return hal::BusStatus::InvalidArg;
    }
    if (async_busy_) {
        return hal::BusStatus::Busy;
    }

    const HAL_StatusTypeDef hal_status =
        HAL_I2C_IsDeviceReady(hi2c_, toHalAddress(dev_addr_7bit), 2U, timeout_ms_);
    return mapHalStatus(hal_status);
}

hal::BusStatus Stm32I2cBus::writeMemBlocking(uint8_t dev_addr_7bit,
                                             uint8_t mem_addr,
                                             std::span<const uint8_t> data) {
    if (hi2c_ == nullptr || dev_addr_7bit > 0x7FU || data.empty() ||
        data.size() > std::numeric_limits<uint16_t>::max()) {
        return hal::BusStatus::InvalidArg;
    }
    if (async_busy_) {
        return hal::BusStatus::Busy;
    }

    const HAL_StatusTypeDef hal_status = HAL_I2C_Mem_Write(
        hi2c_,
        toHalAddress(dev_addr_7bit),
        mem_addr,
        I2C_MEMADD_SIZE_8BIT,
        const_cast<uint8_t*>(data.data()),
        static_cast<uint16_t>(data.size()),
        timeout_ms_);

    return mapHalStatus(hal_status);
}

hal::BusStatus Stm32I2cBus::readMemBlocking(uint8_t dev_addr_7bit,
                                            uint8_t mem_addr,
                                            std::span<uint8_t> data) {
    if (hi2c_ == nullptr || dev_addr_7bit > 0x7FU || data.empty() ||
        data.size() > std::numeric_limits<uint16_t>::max()) {
        return hal::BusStatus::InvalidArg;
    }
    if (async_busy_) {
        return hal::BusStatus::Busy;
    }

    const HAL_StatusTypeDef hal_status = HAL_I2C_Mem_Read(
        hi2c_,
        toHalAddress(dev_addr_7bit),
        mem_addr,
        I2C_MEMADD_SIZE_8BIT,
        data.data(),
        static_cast<uint16_t>(data.size()),
        timeout_ms_);

    return mapHalStatus(hal_status);
}

hal::BusStatus Stm32I2cBus::writeMemAsync(uint8_t dev_addr_7bit,
                                          uint8_t mem_addr,
                                          std::span<const uint8_t> data,
                                          hal::TransferCallback cb) {
    if (hi2c_ == nullptr || dev_addr_7bit > 0x7FU || data.empty() ||
        data.size() > std::numeric_limits<uint16_t>::max()) {
        return hal::BusStatus::InvalidArg;
    }
    if (async_busy_) {
        return hal::BusStatus::Busy;
    }

    pending_cb_ = cb;
    async_busy_ = true;

    const HAL_StatusTypeDef hal_status = HAL_I2C_Mem_Write_DMA(
        hi2c_,
        toHalAddress(dev_addr_7bit),
        mem_addr,
        I2C_MEMADD_SIZE_8BIT,
        const_cast<uint8_t*>(data.data()),
        static_cast<uint16_t>(data.size()));

    if (hal_status != HAL_OK) {
        pending_cb_ = {};
        async_busy_ = false;
    }

    return mapHalStatus(hal_status);
}

void Stm32I2cBus::dispatchIsrCallback(I2C_HandleTypeDef* hi2c, hal::BusStatus status) {
    for (auto* bus : instances_) {
        if (bus != nullptr && bus->hi2c_ == hi2c) {
            bus->onTransferComplete(status);
            break;
        }
    }
}

void Stm32I2cBus::onTransferComplete(hal::BusStatus status) {
    const hal::TransferCallback cb = pending_cb_;
    pending_cb_ = {};
    async_busy_ = false;

    if (cb.fn != nullptr) {
        cb.fn(cb.ctx, status);
    }
}

hal::BusStatus Stm32I2cBus::mapHalStatus(HAL_StatusTypeDef status) {
    switch (status) {
        case HAL_OK:
            return hal::BusStatus::Ok;
        case HAL_BUSY:
            return hal::BusStatus::Busy;
        case HAL_TIMEOUT:
            return hal::BusStatus::Timeout;
        default:
            return hal::BusStatus::Error;
    }
}

uint16_t Stm32I2cBus::toHalAddress(uint8_t dev_addr_7bit) {
    return static_cast<uint16_t>(static_cast<uint16_t>(dev_addr_7bit) << 1U);
}

}  // namespace bsp

extern "C" void HAL_I2C_MemTxCpltCallback(I2C_HandleTypeDef* hi2c) {
    bsp::Stm32I2cBus::dispatchIsrCallback(hi2c, hal::BusStatus::Ok);
}

extern "C" void HAL_I2C_ErrorCallback(I2C_HandleTypeDef* hi2c) {
    const auto status = (HAL_I2C_GetError(hi2c) == HAL_I2C_ERROR_TIMEOUT)
                            ? hal::BusStatus::Timeout
                            : hal::BusStatus::Error;
    bsp::Stm32I2cBus::dispatchIsrCallback(hi2c, status);
}