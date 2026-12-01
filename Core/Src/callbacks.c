#include "shared.h"

void HAL_GPIO_EXTI_Rising_Callback(uint16_t GPIO_Pin) {
    if (GPIO_Pin == GPIO_PIN_2) {
        Servo_HomeISR();
    } else if (GPIO_Pin == GPIO_PIN_13) {
        Storm_ISR();
    }
}