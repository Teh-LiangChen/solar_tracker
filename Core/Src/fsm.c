/* Core/Src/fsm.c */
#include "fsm.h"

/*
typedef enum {
    STATE_INIT = 0,
    STATE_SUN_TRACKING,
    STATE_NIGHT_SLEEP,
    STATE_BATTERY_LOW,
    STATE_OVERVOLTAGE,
    STATE_STORM_STOW,
    STATE_FAULT
} system_state_t;
*/

void FSM_Init(void) {
	static volatile system_state_t sys_state = STATE_INIT;
}

static uint32_t previous_bright_timestamp = 0;
static uint8_t undervoltage_history = 0;
static uint8_t overvoltage_history = 0;
static uint8_t intense_light_history = 0;

//void FSM_Update(uint16_t lightIntensity, uint16_t batteryPower) {
void FSM_Update() {
	// ldr_east_mv ldr_west_mv battery_mv
	switch(sys_state){
		case STATE_SUN_TRACKING: {
			uint32_t current_time = HAL_GetTick();
			// Account for mechanical bouncing
			if(battery_mv < 3200){ // Check battery first
				undervoltage_history = undervoltage_history << 1 | 1;
			} else{
				undervoltage_history = undervoltage_history << 1 | 0;
			}
			if(battery_mv > 4250){
				overvoltage_history = overvoltage_history << 1 | 1;
			} else{
				overvoltage_history = overvoltage_history << 1 | 0;
			}
			if(ldr_east_mv < 300 && ldr_west_mv < 300){ // light intensity is low
				intense_light_history = intense_light_history << 1 | 1;
			}else{
				intense_light_history = intense_light_history << 1 | 0;
			}
			
			
			if(undervoltage_history == 0xFF){ // Check battery first
				sys_state = STATE_BATTERY_LOW;
			} else if(overvoltage_history == 0xFF){
				sys_state = STATE_OVERVOLTAGE;
			} else if(intense_light_history == 0x00){ // light intensity is low
				if (current_time - previous_bright_timestamp > 5000){
					sys_state = STATE_NIGHT_SLEEP; // Must be night!
				}
			}else{
				previous_bright_timestamp = current_time; // still bright
			}
			
			
			break;
		}
		case STATE_NIGHT_SLEEP:
			// TODO: __WFI()
			break;
		case STATE_BATTERY_LOW:
			break;
		case STATE_OVERVOLTAGE:
			break;
		case STATE_STORM_STOW:
			break;
		case STATE_FAULT:
			break;
		default:
			sys_state = STATE_INIT;
			break;
	}
}