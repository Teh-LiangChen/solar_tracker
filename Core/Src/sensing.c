#include "sensing.h"

void Sensing_Init(void) {
    /* TODO (Person 2): Initialize FIR filter buffers */
}

void Sensing_Update(void) {
    /* TODO (Person 2): Snapshot adc_dma_buf every LDR_SAMPLE_MS / VREFINT_SAMPLE_MS */
}

int16_t Sensing_GetDeltaMv(void) {
    return (int16_t)ldr_east_mv - (int16_t)ldr_west_mv;
}