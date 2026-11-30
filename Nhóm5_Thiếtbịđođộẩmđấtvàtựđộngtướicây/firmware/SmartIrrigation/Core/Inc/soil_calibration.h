#ifndef INC_SOIL_CALIBRATION_H_
#define INC_SOIL_CALIBRATION_H_

#include <stdbool.h>
#include <stdint.h>
#include "app_config.h"

#define SOIL_CAL_SETTLE_MS     20000U
#define SOIL_CAL_SAMPLE_MS      1000U
#define SOIL_CAL_SAMPLE_COUNT     60U
#define SOIL_CAL_RESULT_PAGE_MS 2000U

typedef enum
{
    SOIL_CAL_IDLE = 0,
    SOIL_CAL_SETTLING,
    SOIL_CAL_SAMPLING,
    SOIL_CAL_DONE
} soil_cal_state_t;

/* Snapshot nho cho LCD/debug; mang 60 mau chi nam trong soil_calibration.c. */
typedef struct
{
    soil_cal_state_t state;
    uint32_t started_at_ms;
    uint32_t last_sample_ms;
    uint32_t finished_at_ms;
    uint16_t count;
    uint16_t minimum;
    uint16_t maximum;
    uint16_t mean_x10;    /* Lam tron den 0.1 ADC; khong dung float. */
    uint16_t median_x10;  /* Trung binh hai gia tri giua: chinh xac 0.0/0.5. */
} soil_calibration_t;

#if !SOIL_SENSOR_CALIBRATED
/* Init/start/update/on_sample deu duoc goi khi giu systemDataMutex.
   Chi task Sensor goi on_sample, mot lan cho moi lan doc ADC moi.
   sampled_at_ms la thoi diem BAT DAU doc ADC, khong phai chu ky LCD. */
void soil_calibration_init(soil_calibration_t *cal);
void soil_calibration_start(soil_calibration_t *cal, uint32_t now_ms);
void soil_calibration_update(soil_calibration_t *cal, uint32_t now_ms);
void soil_calibration_on_sample(soil_calibration_t *cal, uint16_t raw,
                                bool valid, uint32_t sampled_at_ms);

/* Chi doc snapshot; moi buffer can 17 byte (16 ky tu + NUL). */
void soil_calibration_format(const soil_calibration_t *cal, uint16_t raw,
                             bool valid, uint32_t now_ms,
                             char line1[17], char line2[17]);
#endif

#endif /* INC_SOIL_CALIBRATION_H_ */
