#include "app_main.h"

#include "cmsis_os2.h"
#include "main.h"

void app_main(void) {
    // If you set the User Label in CubeMX, you can also use STATUS_LED_GPIO_Port / STATUS_LED_Pin
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET);

    for (;;) {
        HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_8);
        osDelay(500);
    }
}