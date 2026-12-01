#include "servo.h"

void Servo_Init(void) {
    Servo_Stop();
}

void Servo_Update(void) {
    /* TODO (Person 2): Handle non-blocking 200 ms tracking pulse & homing timeout */
}

void Servo_Run(int8_t dir) {
    (void)dir;
    /* TODO (Person 2): Set TIM1->CCR1 to SERVO_CW_US or SERVO_CCW_US if !servo_locked */
}

void Servo_Stop(void) {
    TIM1->CCR1 = SERVO_STOP_US;
    servo_cmd = 0;
    servo_locked = 1;
}

void Servo_HomeISR(void) {
    home_limit_hit = 1;
    TIM1->CCR1 = SERVO_STOP_US;
}