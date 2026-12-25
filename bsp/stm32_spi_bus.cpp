#include "stm32_spi_bus.hpp"

#include <limits>

namespace bsp {

Stm32SpiBus::Stm32SpiBus(SPI_HandleTypeDef* hspi,
                         GPIO_TypeDef* cs_port,
                         uint16_t cs_pin,
                         uint32_t timeout_ms)
    : hspi_(hspi),
      cs_port_(cs_port),
      cs_pin_(cs_pin),
      timeout_ms_(timeout_ms) {}

hal::BusStatus Stm32SpiBus::transferBlocking(std::span<const uint8_t> tx,
                                             std::span<uint8_t> rx) {
    if (hspi_ == nullptr || cs_port_ == nullptr) {
        return hal::BusStatus::InvalidArg;
    }

    const bool has_tx = !tx.empty();
    const bool has_rx = !rx.empty();

    if (!has_tx && !has_rx) {
        return hal::BusStatus::InvalidArg;
    }

    if (has_tx && has_rx && tx.size() != rx.size()) {
        return hal::BusStatus::InvalidArg;
    }

    const size_t len = has_tx ? tx.size() : rx.size();
    if (len > std::numeric_limits<uint16_t>::max()) {
        return hal::BusStatus::InvalidArg;
    }

    // Assert active-low chip select
    HAL_GPIO_WritePin(cs_port_, cs_pin_, GPIO_PIN_RESET);

    HAL_StatusTypeDef hal_status = HAL_ERROR;
    const auto size = static_cast<uint16_t>(len);

    // const_cast preserves compatibility across older/newer STM32 HAL signatures
    if (has_tx && has_rx) {
        hal_status = HAL_SPI_TransmitReceive(
            hspi_, const_cast<uint8_t*>(tx.data()), rx.data(), size, timeout_ms_);
    } else if (has_tx) {
        hal_status = HAL_SPI_Transmit(
            hspi_, const_cast<uint8_t*>(tx.data()), size, timeout_ms_);
    } else {
        hal_status = HAL_SPI_Receive(hspi_, rx.data(), size, timeout_ms_);
    }

    // Always release chip select before returning
    HAL_GPIO_WritePin(cs_port_, cs_pin_, GPIO_PIN_SET);

    return mapHalStatus(hal_status);
}

hal::BusStatus Stm32SpiBus::mapHalStatus(HAL_StatusTypeDef status) {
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

}  // namespace bsp