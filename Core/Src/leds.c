#include "leds.h"

void Leds_Init(void) {}
void Leds_Update(void) {}

void Storm_ISR(void) {
    storm_flag = 1;
    Servo_Stop();
}