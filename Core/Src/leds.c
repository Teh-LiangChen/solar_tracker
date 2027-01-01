/* Core/Src/leds.c
 * Person 3: status lights and storm button.
 * Blue LED (PB7) shows the battery zone.
 * Green LED (PC7), Red LED (PA9) and buzzer (PB3) show the system mode.
 */
#include "leds.h"

static uint32_t blink_tick = 0;   /* when we last flipped the blink */
static uint8_t  blink_on   = 0;   /* 1 = light on, 0 = light off     */

static uint32_t chirp_tick = 0;   /* Overvoltage chirp */
static uint8_t  chirp_on   = 0;
static uint32_t storm_tick = 0;   /* Storm: 1 = Red's turn, 0 = Blue's turn */
static uint8_t  storm_red  = 0;
static uint32_t fault_tick = 0;   /* Fault flash */
static uint8_t  fault_on   = 0;

static uint32_t button_tick = 0;  /* when the storm button last counted */

/* Green, Red and buzzer: show the system mode (sys_state) */
static void Leds_ShowMode(void)
{
    uint8_t green  = 0;           /* start with everything off */
    uint8_t red    = 0;
    uint8_t buzzer = 0;

    /* Keep the three patterns running. Elapsed() never waits */
    if (Elapsed(&chirp_tick, chirp_on ? CHIRP_ON_MS : CHIRP_OFF_MS)) {
        chirp_on = !chirp_on;
    }
    if (Elapsed(&storm_tick, STORM_SWAP_MS)) {
        storm_red = !storm_red;
    }
    if (Elapsed(&fault_tick, FAULT_FLASH_MS)) {
        fault_on = !fault_on;
    }

    switch (sys_state) {
    case STATE_SUN_TRACKING:
        green = 1;
        break;
    case STATE_OVERVOLTAGE:
        red    = 1;
        buzzer = chirp_on;
        break;
    case STATE_STORM_STOW:
        red = storm_red;
        break;
    case STATE_FAULT:
        red    = fault_on;
        buzzer = fault_on;
        break;
    default:                      /* INIT, NIGHT, BATTERY_LOW: all off */
        break;
    }

    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, green  ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_9, red    ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_3, buzzer ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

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

    /* Some modes take over the Blue LED */
    if (sys_state == STATE_STORM_STOW) {
        duty = storm_red ? LED_PWM_OFF : LED_PWM_FULL;     /* opposite of Red */
    } else if (sys_state == STATE_NIGHT_SLEEP || sys_state == STATE_FAULT) {
        duty = LED_PWM_OFF;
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
    Leds_ShowMode();
    Leds_ShowCharge();
}

/* Storm button (PC13). Runs inside the interrupt, so keep it short */
void Storm_ISR(void)
{
    if (sys_state == STATE_STORM_STOW) {
        return;                            /* already in storm mode */
    }
    if (Elapsed(&button_tick, DEBOUNCE_MS)) {
        Servo_Stop();                      /* safety first: stop the motor */
        storm_flag = 1;                    /* tell the FSM about the storm */
    }
}

/* The board's button driver calls this when the blue button is pressed */
void BSP_PB_Callback(Button_TypeDef Button)
{
    if (Button == BUTTON_USER) {
        Storm_ISR();
    }
}
