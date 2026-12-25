#include "stm32_delay.hpp"

#include "cmsis_os2.h"
#include "stm32l4xx_hal.h"

namespace bsp {

void Stm32Delay::delayMs(uint32_t ms) {
    if (ms == 0) {
        return;
    }

    if (osKernelGetState() == osKernelRunning) {
        // Assumes CubeMX default FreeRTOS tick rate of 1000 Hz (1 ms/tick)
        osDelay(ms);
    } else {
        HAL_Delay(ms);
    }
}

void Stm32Delay::delayUs(uint32_t us) {
    if (us == 0) {
        return;
    }

    ensureDwtEnabled();

    const uint32_t start = DWT->CYCCNT;
    const uint32_t ticks = us * (SystemCoreClock / 1'000'000U);

    // Unsigned subtraction handles 32-bit counter wrap-around safely
    while ((DWT->CYCCNT - start) < ticks) {
    }
}

void Stm32Delay::ensureDwtEnabled() {
    if ((DWT->CTRL & DWT_CTRL_CYCCNTENA_Msk) == 0U) {
        CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
        DWT->CYCCNT = 0U;
        DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    }
}

}  // namespace bsp