#include "soil_sensor.h"

#include "adc.h"
#include "app_config.h"

#define SOIL_ADC_TIMEOUT_MS 10U
static bool adc_ready;

void soil_sensor_init(void)
{
    adc_ready = (HAL_ADCEx_Calibration_Start(&hadc1) == HAL_OK);
}

bool soil_sensor_read_raw(uint16_t *raw)
{
    if ((raw == NULL) || !adc_ready || (hadc1.Instance != ADC1))
    {
        return false;
    }

    uint32_t sum = 0U;
    for (uint32_t sample = 0U; sample < SOIL_AVERAGE_SAMPLES; sample++)
    {
        if (HAL_ADC_Start(&hadc1) != HAL_OK)
        {
            (void)HAL_ADC_Stop(&hadc1);
            return false;
        }

        if (HAL_ADC_PollForConversion(&hadc1, SOIL_ADC_TIMEOUT_MS) != HAL_OK)
        {
            (void)HAL_ADC_Stop(&hadc1);
            return false;
        }

        sum += HAL_ADC_GetValue(&hadc1);
        if (HAL_ADC_Stop(&hadc1) != HAL_OK)
        {
            return false;
        }
    }

    *raw = (uint16_t)(sum / SOIL_AVERAGE_SAMPLES);
    return true;
}

bool soil_sensor_convert_percent(uint16_t raw, uint8_t *percent)
{
    const uint32_t low = (SOIL_ADC_DRY < SOIL_ADC_WET) ? SOIL_ADC_DRY : SOIL_ADC_WET;
    const uint32_t high = (SOIL_ADC_DRY > SOIL_ADC_WET) ? SOIL_ADC_DRY : SOIL_ADC_WET;
    if (percent == NULL || !SOIL_SENSOR_CALIBRATED || SOIL_ADC_DRY == SOIL_ADC_WET ||
        SOIL_ADC_DRY > 4095U || SOIL_ADC_WET > 4095U || raw > 4095U ||
        (uint32_t)raw + SOIL_ADC_MARGIN < low || raw > high + SOIL_ADC_MARGIN)
    {
        return false;
    }
    int32_t numerator = ((int32_t)raw - (int32_t)SOIL_ADC_DRY) * 100;
    int32_t denominator = (int32_t)SOIL_ADC_WET - (int32_t)SOIL_ADC_DRY;
    int32_t mapped = numerator / denominator;

    if (mapped < 0)
    {
        mapped = 0;
    }
    else if (mapped > 100)
    {
        mapped = 100;
    }

    *percent = (uint8_t)mapped;
    return true;
}

bool soil_sensor_read_percent(uint8_t *percent)
{
    uint16_t raw;
    return soil_sensor_read_raw(&raw) && soil_sensor_convert_percent(raw, percent);
}
