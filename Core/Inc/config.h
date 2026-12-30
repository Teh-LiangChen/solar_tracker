#ifndef CONFIG_H
#define CONFIG_H

/* Servo pulse widths (microseconds, 1 timer tick = 1 us) */
#define SERVO_STOP_US        1500
#define SERVO_CW_US          1620
#define SERVO_CCW_US         1380
#define SERVO_PULSE_MS       200      /* Tracking nudge duration */
#define SERVO_HOME_TIMEOUT_MS 15000   /* Fault if home sensor never triggers */

/* Light tracking thresholds (mV) */
#define LDR_DEADBAND_MV      300      /* |East - West| > 0.3 V */
#define NIGHT_THRESHOLD_MV   300      /* Both LDRs below 0.3 V */
#define NIGHT_DEBOUNCE_MS    5000

/* Battery thresholds after potentiometer scaling (mV) */
#define BAT_LOW_MV           3200
#define BAT_BULK_MAX_MV      3800
#define BAT_FLOAT_MIN_MV     4150
#define BAT_OVERVOLT_MV      4250
#define BAT_HYST_MV          50       /* Hysteresis to prevent flicker */
#define BAT_SCALE_MIN_MV     2800     /* Pot at 0.0 V */
#define BAT_SCALE_MAX_MV     4600     /* Pot at 3.3 V */
#define POT_FULL_SCALE_MV    3300     /* Pot wiper voltage at full turn */
#define BATTERY_UPDATE_MS    200      /* Re-check battery zone at 5 Hz */

/* Blue LED PWM duty ticks (ARR = 999, so 1000 = 100% solid ON) */
#define LED_PWM_FULL         1000
#define LED_PWM_HALF         500
#define LED_PWM_OFF          0
#define LED_LOW_BLINK_MS     500      /* 0.5 s on + 0.5 s off = 1 Hz */

/* Green LED, Red LED and buzzer patterns (ms) */
#define CHIRP_ON_MS          100      /* Overvoltage: beep for 100 ms... */
#define CHIRP_OFF_MS         900      /* ...then quiet for 900 ms */
#define STORM_SWAP_MS        250      /* Storm: Red and Blue swap */
#define FAULT_FLASH_MS       100      /* Fault: flash and beep at 5 Hz */

/* Non-blocking task periods (ms) - NO HAL_Delay() allowed */
#define LDR_SAMPLE_MS        200      /* 5 Hz */
#define VREFINT_SAMPLE_MS    1000     /* 1 Hz */
#define TELEMETRY_MS         500      /* 2 Hz */
#define DEBOUNCE_MS          30

/* Power-of-two FIR filter shift (2 -> 4-sample average using >> 2) */
#define FILTER_SHIFT         2

#endif /* CONFIG_H */