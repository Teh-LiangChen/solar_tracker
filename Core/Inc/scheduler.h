#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "main.h"
#include <stdint.h>

/* Unsigned subtraction safely handles 32-bit HAL_GetTick() wraparound */
static inline uint8_t Elapsed(uint32_t *last, uint32_t period) {
    uint32_t now = HAL_GetTick();
    if ((uint32_t)(now - *last) >= period) {
        *last = now;
        return 1;
    }
    return 0;
}

#endif /* SCHEDULER_H */