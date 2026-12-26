#include "app_main.h"

#include <array>
#include <cstddef>
#include <cstdint>

#include "cmsis_os2.h"
#include "lp5868.hpp"
#include "stm32_delay.hpp"
#include "stm32_i2c_bus.hpp"
#include "stm32l4xx_hal.h"

extern "C" I2C_HandleTypeDef hi2c1;
extern "C" I2C_HandleTypeDef hi2c2;

namespace {

constexpr uint32_t kFlagI2c1Done = 1U << 0U;
constexpr uint32_t kFlagI2c2Done = 1U << 1U;
constexpr uint32_t kAllBusFlags = kFlagI2c1Done | kFlagI2c2Done;

using FrameBuffer = std::array<uint8_t, drivers::Lp5868::kNumLeds>;

// Persistent static SRAM buffers (never stack-allocated for DMA transfers)
std::array<FrameBuffer, 4> g_frames{};

struct BusChain {
    drivers::Lp5868* first = nullptr;
    drivers::Lp5868* second = nullptr;
    const FrameBuffer* first_frame = nullptr;
    const FrameBuffer* second_frame = nullptr;
    osThreadId_t notify_task = nullptr;
    uint32_t done_flag = 0;
    volatile hal::BusStatus status = hal::BusStatus::Ok;
    volatile bool on_second = false;
};

void onBusTransferComplete(void* ctx, hal::BusStatus status) {
    auto* chain = static_cast<BusChain*>(ctx);

    if (status != hal::BusStatus::Ok) {
        chain->status = status;
        osThreadFlagsSet(chain->notify_task, chain->done_flag);
        return;
    }

    if (!chain->on_second) {
        chain->on_second = true;
        const hal::TransferCallback next_cb{&onBusTransferComplete, chain};
        const auto next_status =
            chain->second->writeFrame8BitAsync(*chain->second_frame, next_cb);
        if (next_status != hal::BusStatus::Ok) {
            chain->status = next_status;
            osThreadFlagsSet(chain->notify_task, chain->done_flag);
        }
        return;
    }

    chain->status = hal::BusStatus::Ok;
    osThreadFlagsSet(chain->notify_task, chain->done_flag);
}

hal::BusStatus startBusChain(BusChain& chain) {
    chain.status = hal::BusStatus::Busy;
    chain.on_second = false;
    const hal::TransferCallback cb{&onBusTransferComplete, &chain};
    return chain.first->writeFrame8BitAsync(*chain.first_frame, cb);
}

[[noreturn]] void blinkFaultForever() {
    for (;;) {
        HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_8);
        osDelay(100);
    }
}

}  // namespace

void app_main(void) {
    // Keep IMU CSB high and V_SYNC / STATUS_LED low before init
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_9, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_4, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET);

    osDelay(10);

    bsp::Stm32Delay delay;
    bsp::Stm32I2cBus i2c1(&hi2c1);
    bsp::Stm32I2cBus i2c2(&hi2c2);

    drivers::Lp5868 led1(i2c1, 0x40U, delay);  // U2A: LED Matrix 1
    drivers::Lp5868 led2(i2c1, 0x44U, delay);  // U3A: LED Matrix 2
    drivers::Lp5868 led3(i2c2, 0x48U, delay);  // U4A: LED Matrix 3
    drivers::Lp5868 led4(i2c2, 0x4CU, delay);  // U5A: LED Matrix 4

    drivers::Lp5868::Config cfg{};
    cfg.refresh_mode = drivers::Lp5868::RefreshMode::Mode2_8BitVsync;

    std::array<drivers::Lp5868*, 4> matrices = {&led1, &led2, &led3, &led4};
    for (auto* matrix : matrices) {
        if (matrix->init(cfg) != hal::BusStatus::Ok) {
            blinkFaultForever();
        }
    }

    const osThreadId_t self_task = osThreadGetId();

    BusChain bus1_chain{
        &led1, &led2, &g_frames[0], &g_frames[1], self_task, kFlagI2c1Done};
    BusChain bus2_chain{
        &led3, &led4, &g_frames[2], &g_frames[3], self_task, kFlagI2c2Done};

    volatile uint32_t frame_count = 0;
    bool phase = false;

    for (;;) {
        // Alternate diagonal pairs (U2A+U5A vs. U3A+U4A) so both I2C buses carry active data
        g_frames[0].fill(phase ? 0x00U : 0x60U);
        g_frames[1].fill(phase ? 0x60U : 0x00U);
        g_frames[2].fill(phase ? 0x60U : 0x00U);
        g_frames[3].fill(phase ? 0x00U : 0x60U);

        osThreadFlagsClear(kAllBusFlags);

        const auto s1 = startBusChain(bus1_chain);
        const auto s2 = startBusChain(bus2_chain);
        if (s1 != hal::BusStatus::Ok || s2 != hal::BusStatus::Ok) {
            blinkFaultForever();
        }

        const uint32_t flags = osThreadFlagsWait(kAllBusFlags, osFlagsWaitAll, 100U);
        const bool wait_ok =
            ((flags & 0x80000000U) == 0U) && ((flags & kAllBusFlags) == kAllBusFlags);

        if (!wait_ok || bus1_chain.status != hal::BusStatus::Ok ||
            bus2_chain.status != hal::BusStatus::Ok) {
            blinkFaultForever();
        }

        ++frame_count;  // Set breakpoint here to confirm DMA finished BEFORE LEDs update

        // Latch all 4 matrices simultaneously with a >= 200 us V_SYNC pulse on PB4
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_4, GPIO_PIN_SET);
        delay.delayUs(250);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_4, GPIO_PIN_RESET);

        HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_8);
        phase = !phase;
        osDelay(500);
    }
}