#pragma once

#include <cstdint>

#include "hal/i_delay.hpp"

namespace bsp {

class Stm32Delay final : public hal::IDelay {
public:
    Stm32Delay() = default;

    void delayMs(uint32_t ms) override;
    void delayUs(uint32_t us) override;

private:
    static void ensureDwtEnabled();
};

}  // namespace bsp