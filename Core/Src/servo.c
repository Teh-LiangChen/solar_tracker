#include "servo.h"

static uint32_t timestamp = 0;
// volatile int8_t trigger = 99;

void Servo_Init(void) {
    home_limit_hit = 0;
    Servo_Stop();
}

void Servo_Update(void) {
    // int8_t local_trigger = trigger;
    // if (trigger != 99)
    // {
    //     trigger = 99;
    //     Servo_Run(local_trigger);
    // }
    /* TODO (Person 2): Handle non-blocking 200 ms tracking pulse & homing timeout */
    switch (servo_cmd)
    {
        case 1:
        case -1:
        if (Elapsed(&timestamp, SERVO_PULSE_MS)) Servo_Stop();
        break;

        case (2):
        if(Elapsed(&timestamp, SERVO_HOME_TIMEOUT_MS)) Servo_Stop();
        break;

        default:
        break;
    }
}

void Servo_Run(int8_t dir) {
    /* TODO (Person 2): Set TIM1->CCR1 to SERVO_CW_US or SERVO_CCW_US if !servo_locked */
    uint32_t primask;
    switch(dir)
    {
        case 0:
        Servo_Stop();
        break;

        case 1:
        primask = Critical_Enter();
        if(!servo_locked)
        {
            timestamp = HAL_GetTick();
            TIM1->CCR1 = SERVO_CW_US;
            servo_cmd = dir; 
        }
        Critical_Exit(primask);
        break;

        case -1:
        primask = Critical_Enter();
        if(!servo_locked)
        {
            timestamp = HAL_GetTick();
            TIM1->CCR1 = SERVO_CCW_US;
            servo_cmd = dir;
        }
        Critical_Exit(primask);
        break;

        case 2:
        primask = Critical_Enter();
        if(!servo_locked)
        {
            if (HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_2) == GPIO_PIN_SET) 
            {
                home_limit_hit = 1;
                Servo_Stop();
            }
            else 
            {
                timestamp = HAL_GetTick();
                home_limit_hit = 0;
                TIM1->CCR1 = SERVO_CW_US;
                servo_cmd = dir;
            }
        }
        Critical_Exit(primask);
        break;

        default:
        break;
    }
}

void Servo_Stop(void) {
    TIM1->CCR1 = SERVO_STOP_US;
    servo_cmd = 0;
    servo_locked = 1;
}

void Servo_HomeISR(void) {
    Servo_Stop();
    home_limit_hit = 1;
}