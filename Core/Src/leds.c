/* Core/Src/leds.c
 * Person 3: status lights and storm button.
 * Done so far: Blue LED (PB7) shows the battery charging zone.
 */
#include "leds.h"

static uint32_t blink_tick = 0;   /* when we last flipped the blink */
static uint8_t  blink_on   = 0;   /* 1 = light on, 0 = light off     */

/* Blue LED (PB7, TIM4 channel 2): brightness shows the battery zone.
 *   LOW         blinks at 1 Hz
 *   BULK        100%
 *   ABSORPTION  50%
 *   FLOAT       0%
 *   OVERVOLT    forced off by the timer
 */
static void Leds_ShowCharge(void)
{
    uint32_t duty = LED_PWM_OFF;
    uint32_t mode = TIM_CCMR1_OC2M_2 | TIM_CCMR1_OC2M_1;   /* normal PWM */

    /* Flip the blink every 500 ms: 500 ms on + 500 ms off = 1 Hz.
       Elapsed() only checks the clock, it never waits */
    if (Elapsed(&blink_tick, LED_LOW_BLINK_MS)) {
        blink_on = !blink_on;
    }

    /* Ask battery.c for the zone, then choose the brightness */
    switch (Battery_GetStage()) {
    case BAT_STAGE_LOW:
        duty = blink_on ? LED_PWM_FULL : LED_PWM_OFF;      /* 1 Hz pulse */
        break;
    case BAT_STAGE_BULK:
        duty = LED_PWM_FULL;                               /* 100% */
        break;
    case BAT_STAGE_ABSORPTION:
        duty = LED_PWM_HALF;                               /* 50% */
        break;
    case BAT_STAGE_OVERVOLT:
        mode = TIM_CCMR1_OC2M_2;                           /* force pin low */
        break;
    default:                                               /* FLOAT: 0% */
        break;
    }

    /* This lights the LED: 1000 = on, 500 = dimmer, 0 = off */
    TIM4->CCR2  = duty;

    /* Change only the OC2M bits (channel 2 mode), keep the other bits */
    TIM4->CCMR1 = (TIM4->CCMR1 & ~TIM_CCMR1_OC2M) | mode;
}

/* Runs once at power-on */
void Leds_Init(void)
{
    /* Connect the Blue LED pin (PB7) to TIM4 channel 2.
       CubeMX put this channel on PD13, which has no LED. PD13 stays on
       and carries the same signal */
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin       = GPIO_PIN_7;
    gpio.Mode      = GPIO_MODE_AF_PP;      /* a timer controls the pin */
    gpio.Pull      = GPIO_NOPULL;
    gpio.Speed     = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate = GPIO_AF2_TIM4;        /* that timer is TIM4 */
    HAL_GPIO_Init(GPIOB, &gpio);
}

/* Called again and again from the main loop */
void Leds_Update(void)
{
    Leds_ShowCharge();
}

void Storm_ISR(void) {
    storm_flag = 1;
    Servo_Stop();
}
