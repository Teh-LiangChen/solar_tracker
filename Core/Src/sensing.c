#include "sensing.h"
#include "config.h"
#include "shared.h"
#include "scheduler.h"

#define INIT_VOLT 3300
#define SAMPLE_SIZE (1 << FILTER_SHIFT)
#define SAMPLE_SIZE_MASK (SAMPLE_SIZE - 1)
#define LDR_EAST_CHANNEL 0
#define LDR_WEST_CHANNEL 1
#define BATTERY_CHANNEL 2
#define VREFINT_CHANNEL 3

typedef struct  
{
    uint16_t sample[SAMPLE_SIZE];
    uint16_t sum;           //only accept max sample size of 16
    uint8_t index;          //point to oldest sample
    uint8_t is_first_data;  //positive value for true, 0 for false
} filter_data_t;

static filter_data_t ldr_east_filter;
static filter_data_t ldr_west_filter;
static filter_data_t battery_filter;

static uint32_t ldr_sample_tick;
static uint32_t vrefint_sample_tick;

static void filter_reset(filter_data_t* data)
{
    for (int i = 0; i < (SAMPLE_SIZE); i++)
        {
            data->sample[i] = 0;
        }
    data->sum = 0;
    data->index = 0;
    data->is_first_data = 1;
}

static uint16_t filter_update(filter_data_t* data, uint16_t new_sample)
{
    if(data->is_first_data)
    {
        for (int i = 0; i < (SAMPLE_SIZE); i++)
        {
            data->sample[i] = new_sample;
            data->sum += new_sample;
        }
        data->index = 0;
        data->is_first_data = 0;

        return data->sum >> FILTER_SHIFT;
    }

    data->sum -= data->sample[data->index];
    data->sample[data->index++] = new_sample;
    data->index &= SAMPLE_SIZE_MASK;
    data->sum += new_sample;
    
    return data->sum >> FILTER_SHIFT;
}

void Sensing_Init(void) 
{
    /* TODO (Person 2): Initialize FIR filter buffers */
    filter_reset(&ldr_east_filter);
    filter_reset(&ldr_west_filter);
    filter_reset(&battery_filter);
    ldr_east_mv = 0;
    ldr_west_mv = 0;
    battery_raw_mv = 0;
    vdd_mv = INIT_VOLT;
    ldr_sample_tick = HAL_GetTick();
    vrefint_sample_tick = HAL_GetTick();
}

void Sensing_Update(void) 
{
    /* TODO (Person 2): Snapshot adc_dma_buf every LDR_SAMPLE_MS / VREFINT_SAMPLE_MS */
    
    if (Elapsed(&vrefint_sample_tick, VREFINT_SAMPLE_MS))
    {
        uint16_t vrefint_sample = adc_dma_buf[VREFINT_CHANNEL];

        if (vrefint_sample != 0)
        {
            // calculate in uint32_t as the max value of the multiplication will exceed 16 bits
            uint32_t calculated_vdd_mv = ((uint32_t)(*VREFINT_CAL_ADDR) * VREFINT_CAL_VREF + vrefint_sample / 2) / vrefint_sample;
            vdd_mv = (uint16_t)calculated_vdd_mv;
        }
    }

    if (Elapsed(&ldr_sample_tick, LDR_SAMPLE_MS))
    {
        uint32_t primask = Critical_Enter();
        uint16_t ldr_east_sample = adc_dma_buf[LDR_EAST_CHANNEL];
        uint16_t ldr_west_sample = adc_dma_buf[LDR_WEST_CHANNEL];
        uint16_t battery_sample = adc_dma_buf[BATTERY_CHANNEL];
        Critical_Exit(primask);

        uint32_t calculated_ldr_east_mv = ((uint32_t)ldr_east_sample * vdd_mv + 2048) >> 12; //shifting 12 = 4096
        uint32_t calculated_ldr_west_mv = ((uint32_t)ldr_west_sample * vdd_mv + 2048) >> 12;
        uint32_t calculated_battery_mv = ((uint32_t)battery_sample * vdd_mv + 2048) >> 12;

        ldr_east_mv = filter_update(&ldr_east_filter, (uint16_t)calculated_ldr_east_mv);
        ldr_west_mv = filter_update(&ldr_west_filter, (uint16_t)calculated_ldr_west_mv);
        battery_raw_mv = filter_update(&battery_filter, (uint16_t)calculated_battery_mv);
    }    
}

int16_t Sensing_GetDeltaMv(void) 
{
    return (int16_t)ldr_east_mv - (int16_t)ldr_west_mv;
}