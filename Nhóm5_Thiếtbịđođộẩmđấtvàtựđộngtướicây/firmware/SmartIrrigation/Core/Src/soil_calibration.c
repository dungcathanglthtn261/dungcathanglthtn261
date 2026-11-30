#include "soil_calibration.h"

#if !SOIL_SENSOR_CALIBRATED
#include <stdio.h>

static uint16_t samples[SOIL_CAL_SAMPLE_COUNT];

void soil_calibration_init(soil_calibration_t *cal)
{
    *cal = (soil_calibration_t){ .state = SOIL_CAL_IDLE };
}

void soil_calibration_start(soil_calibration_t *cal, uint32_t now_ms)
{
    *cal = (soil_calibration_t){
        .state = SOIL_CAL_SETTLING,
        .started_at_ms = now_ms
    };
}

void soil_calibration_update(soil_calibration_t *cal, uint32_t now_ms)
{
    if (cal->state == SOIL_CAL_SETTLING &&
        (uint32_t)(now_ms - cal->started_at_ms) >= SOIL_CAL_SETTLE_MS)
    {
        cal->state = SOIL_CAL_SAMPLING;
    }
}

static void finish(soil_calibration_t *cal, uint32_t now_ms)
{
    uint32_t sum = 0U;
    /* Sap xep chen tai cho: toi da 60 mau, khong cap phat/cho/I/O. */
    for (uint32_t i = 0U; i < SOIL_CAL_SAMPLE_COUNT; i++)
    {
        uint16_t value = samples[i];
        sum += value;
        uint32_t j = i;
        while (j > 0U && samples[j - 1U] > value)
        {
            samples[j] = samples[j - 1U];
            j--;
        }
        samples[j] = value;
    }
    cal->minimum = samples[0];
    cal->maximum = samples[SOIL_CAL_SAMPLE_COUNT - 1U];
    cal->mean_x10 = (uint16_t)((sum * 10U + SOIL_CAL_SAMPLE_COUNT / 2U) /
                              SOIL_CAL_SAMPLE_COUNT);
    cal->median_x10 = (uint16_t)((samples[SOIL_CAL_SAMPLE_COUNT / 2U - 1U] +
                                 samples[SOIL_CAL_SAMPLE_COUNT / 2U]) * 5U);
    cal->finished_at_ms = now_ms;
    cal->state = SOIL_CAL_DONE;
}

void soil_calibration_on_sample(soil_calibration_t *cal, uint16_t raw,
                                bool valid, uint32_t sampled_at_ms)
{
    /* Loai lan doc bat dau truoc UP, ke ca khi ket thuc sau UP.
       Phep tru unsigned ho tro HAL tick tran trong phien do. */
    if ((int32_t)(sampled_at_ms - cal->started_at_ms) < 0)
    {
        return;
    }
    soil_calibration_update(cal, sampled_at_ms);
    if (cal->state != SOIL_CAL_SAMPLING || !valid || raw > 4095U ||
        (uint32_t)(sampled_at_ms - cal->started_at_ms) < SOIL_CAL_SETTLE_MS ||
        (cal->count > 0U &&
         (uint32_t)(sampled_at_ms - cal->last_sample_ms) < SOIL_CAL_SAMPLE_MS))
    {
        return;
    }

    /* Khong bu mau bi mat; ADC loi thi cho lan doc MOI tiep theo. */
    samples[cal->count++] = raw;
    cal->last_sample_ms = sampled_at_ms;
    if (cal->count == SOIL_CAL_SAMPLE_COUNT)
    {
        finish(cal, sampled_at_ms);
    }
}

void soil_calibration_format(const soil_calibration_t *cal, uint16_t raw,
                             bool valid, uint32_t now_ms,
                             char line1[17], char line2[17])
{
    unsigned int count = cal->count <= SOIL_CAL_SAMPLE_COUNT ?
                         cal->count : SOIL_CAL_SAMPLE_COUNT;
    if (valid && raw <= 4095U)
    {
        snprintf(line1, 17U, "ADC:%4u N:%02u/60", (unsigned int)raw, count);
    }
    else
    {
        snprintf(line1, 17U, "ADC: ERR N:%02u/60", count);
    }

    switch (cal->state)
    {
    case SOIL_CAL_SETTLING:
    {
        uint32_t elapsed = now_ms - cal->started_at_ms;
        unsigned int seconds = elapsed < SOIL_CAL_SETTLE_MS ?
            (SOIL_CAL_SETTLE_MS - elapsed + 999U) / 1000U : 0U;
        snprintf(line2, 17U, "WAIT:%2us P:OFF", seconds % 100U);
        break;
    }
    case SOIL_CAL_SAMPLING:
        snprintf(line2, 17U, "%s P:OFF", valid ? "READING" : "ADC ERR");
        break;
    case SOIL_CAL_DONE:
        switch (((uint32_t)(now_ms - cal->finished_at_ms) /
                 SOIL_CAL_RESULT_PAGE_MS) % 4U)
        {
        case 0U:
            snprintf(line2, 17U, "MIN:%4u P:OFF", (unsigned int)cal->minimum);
            break;
        case 1U:
            snprintf(line2, 17U, "MAX:%4u P:OFF", (unsigned int)cal->maximum);
            break;
        default:
        {
            bool mean = (((uint32_t)(now_ms - cal->finished_at_ms) /
                          SOIL_CAL_RESULT_PAGE_MS) % 4U) == 2U;
            unsigned int value = mean ? cal->mean_x10 : cal->median_x10;
            snprintf(line2, 17U, "%s:%4u.%u P:OFF", mean ? "AVG" : "MED",
                     value / 10U, value % 10U);
            break;
        }
        }
        break;
    case SOIL_CAL_IDLE:
    default:
        snprintf(line2, 17U, "UP:START P:OFF");
        break;
    }
}
#endif
