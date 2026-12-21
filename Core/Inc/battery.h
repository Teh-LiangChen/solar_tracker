#ifndef BATTERY_H
#define BATTERY_H

#include "shared.h"
#include "config.h"
#include "scheduler.h"

/* Battery zones returned by Battery_GetStage() (numbers match shared.h) */
#define BAT_STAGE_LOW         0   /* below 3.20 V  -> stop tracking motor   */
#define BAT_STAGE_BULK        1   /* 3.20 - 3.80 V -> charge LED 100%       */
#define BAT_STAGE_ABSORPTION  2   /* 3.80 - 4.15 V -> charge LED 50%        */
#define BAT_STAGE_FLOAT       3   /* 4.15 - 4.25 V -> charge LED 0%         */
#define BAT_STAGE_OVERVOLT    4   /* 4.25 V and up -> force charging off    */

#endif /* BATTERY_H */
