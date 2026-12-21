#ifndef SHARED_H
#define SHARED_H

#include "main.h"
#include <stdbool.h>
#include <stdint.h>

/* Scope-safe atomic critical section helpers (prevents multi-byte word tearing) */
static inline uint32_t Critical_Enter(void) {
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    return primask;
}

static inline void Critical_Exit(uint32_t primask) {
    __set_PRIMASK(primask);
}

typedef enum {
    STATE_INIT = 0,
    STATE_SUN_TRACKING,
    STATE_NIGHT_SLEEP,
    STATE_BATTERY_LOW,
    STATE_OVERVOLTAGE,
    STATE_STORM_STOW,
    STATE_FAULT
} system_state_t;

typedef struct {
	volatile uint8_t data[64]; // Size of buffer is 64. Each slot is 1 byte
	volatile uint32_t head; // store address of head. We write here
	volatile uint32_t tail; // store adddress of tail
} RingBuffer_t;

/* Shared volatile state updated across modules */
extern volatile uint16_t adc_dma_buf[4];     /* [0]=East, [1]=West, [2]=Pot, [3]=VREFINT */
extern volatile uint16_t ldr_east_mv;        /* P2 writes */
extern volatile uint16_t ldr_west_mv;        /* P2 writes */
extern volatile uint16_t vdd_mv;             /* P2 writes */
extern volatile uint16_t battery_raw_mv;     /* P2 writes (filtered pot mV) */
extern volatile uint16_t battery_mv;         /* P3 writes (scaled Li-ion mV) */
extern volatile uint8_t  storm_flag;         /* P3 EXTI13 ISR sets */
extern volatile uint8_t  home_limit_hit;     /* P2 EXTI2 ISR sets */
extern volatile uint8_t  servo_locked;       /* Set by Servo_Stop(), cleared ONLY by FSM */
extern volatile int8_t   servo_cmd;          /* P1 FSM writes: -1 CCW, 0 stop, 1 CW, 2 home */
extern volatile system_state_t sys_state;    /* P1 FSM writes */
extern volatile RingBuffer_t rx_q;


/* Person 1: Core FSM & Non-Blocking UART3 Telemetry/CLI */
void FSM_Init(void);
void FSM_Update(void);
void Telemetry_Init(void);
void Telemetry_Update(void);
bool RB_Push(volatile RingBuffer_t *rb, uint8_t ch);
bool RB_Pop(volatile RingBuffer_t *rb, uint8_t* ch);
void cli_print_common(char *msg);
void state_status_update();

/* Person 2: Sensing & Servo Motion */
void Sensing_Init(void);
void Sensing_Update(void);
int16_t Sensing_GetDeltaMv(void);            /* Returns (int16_t)ldr_east_mv - ldr_west_mv */
void Servo_Init(void);
void Servo_Update(void);
void Servo_Run(int8_t dir);
void Servo_Stop(void);                       /* Safe from ISR: sets CCR1=1500 & servo_locked=1 */
void Servo_HomeISR(void);                    /* Called by EXTI2 rising callback */

/* Person 3: Power, Indicators, Storm EXTI & SPI1 SD Card */
void Battery_Init(void);
void Battery_Update(void);
uint8_t Battery_IsLow(void);
uint8_t Battery_IsOvervoltage(void);
uint8_t Battery_GetStage(void);              /* 0=Low, 1=Bulk, 2=Absorption, 3=Float, 4=Overvolt */
void Leds_Init(void);
void Leds_Update(void);
void Storm_ISR(void);                        /* Called by EXTI13 rising callback */
void SDLog_Init(void);
void SDLog_Update(void);

#endif /* SHARED_H */