/* Core/Src/battery.c
 * Person 3: turns the potentiometer reading into a pretend Li-ion battery
 * voltage and decides which charging zone the battery is in.
 */
#include "battery.h"

static uint32_t last_update_tick = 0;               /* for non-blocking timing */
static uint8_t  battery_stage    = BAT_STAGE_BULK;  /* current zone            */

/* Map pot voltage (0..3300 mV) onto battery voltage (2800..4600 mV). */
static uint16_t Battery_ScaleMv(uint16_t pot_mv)
{
    if (pot_mv > POT_FULL_SCALE_MV) {
        pot_mv = POT_FULL_SCALE_MV;                 /* clamp, just in case */
    }
    uint32_t span = BAT_SCALE_MAX_MV - BAT_SCALE_MIN_MV;          /* 1800 mV */
    return (uint16_t)(BAT_SCALE_MIN_MV + ((uint32_t)pot_mv * span) / POT_FULL_SCALE_MV);
}

/* Which zone does this voltage belong to? (no hysteresis here) */
static uint8_t Battery_StageFromMv(uint16_t mv)
{
    if (mv < BAT_LOW_MV)      return BAT_STAGE_LOW;          /* < 3200 */
    if (mv < BAT_BULK_MAX_MV) return BAT_STAGE_BULK;         /* < 3800 */
    if (mv < BAT_FLOAT_MIN_MV) return BAT_STAGE_ABSORPTION;  /* < 4150 */
    if (mv < BAT_OVERVOLT_MV) return BAT_STAGE_FLOAT;        /* < 4250 */
    return BAT_STAGE_OVERVOLT;                               /* >= 4250 */
}

void Battery_Init(void)
{
    last_update_tick = HAL_GetTick();
    battery_stage    = BAT_STAGE_BULK;
    /* battery_mv keeps its safe start value (3700) from main.c */
}

void Battery_Update(void)
{
    /* Only run every BATTERY_UPDATE_MS - no HAL_Delay() */
    if (!Elapsed(&last_update_tick, BATTERY_UPDATE_MS)) {
        return;
    }

    /* Copy the shared value inside a critical section so it can't change
       half-way through while we read it */
    uint32_t key = Critical_Enter();
    uint16_t pot_mv = battery_raw_mv;
    Critical_Exit(key);

    uint16_t mv        = Battery_ScaleMv(pot_mv);
    uint8_t  new_stage = Battery_StageFromMv(mv);

    if (new_stage > battery_stage) {
        /* Going UP a zone: switch straight away, but leaving LOW needs
           an extra BAT_HYST_MV so the motor doesn't turn on and off */
        if (battery_stage != BAT_STAGE_LOW || mv >= BAT_LOW_MV + BAT_HYST_MV) {
            battery_stage = new_stage;
        }
    } else if (new_stage < battery_stage) {
        /* Going DOWN a zone: entering LOW is immediate (protect battery).
           Other zones wait until we are more than BAT_HYST_MV below the
           line, so the LED doesn't flicker at the border */
        if (new_stage == BAT_STAGE_LOW ||
            Battery_StageFromMv(mv + BAT_HYST_MV) < battery_stage) {
            battery_stage = new_stage;
        }
    }

    key = Critical_Enter();
    battery_mv = mv;
    Critical_Exit(key);
}

uint8_t Battery_IsLow(void)
{
    return (battery_stage == BAT_STAGE_LOW);
}

uint8_t Battery_IsOvervoltage(void)
{
    return (battery_stage == BAT_STAGE_OVERVOLT);
}

uint8_t Battery_GetStage(void)
{
    return battery_stage;
}
