/*
 * app_config.h
 *
 *  Created on: Nov 6, 2026
 *      Author: user
 */

#ifndef INC_APP_CONFIG_H_
#define INC_APP_CONFIG_H_

#define SENSOR_PERIOD_MS       1000U
#define BUTTON_PERIOD_MS         20U
#define CONTROL_PERIOD_MS       100U
#define DISPLAY_PERIOD_MS       200U
#define UART_PERIOD_MS         1000U

#define DEFAULT_SETPOINT         60U
#define BUTTON_DEBOUNCE_SAMPLES    3U
#define SOIL_AVERAGE_SAMPLES       8U

/* De 0 khi hieu chuan: UP cho 20 s, thu 60 mau ADC 1 Hz; bom luon OFF.
   Khong tu thay doi DRY/WET. Dat 1 sau khi xem ket qua va nhap moc.
   Hieu chuan tam theo so do: khong khi ~4090, nuoc ~1470.
   Thang tuong doi de thu AUTO; can do lai DRY/WET khi co dat. */
#ifndef SOIL_SENSOR_CALIBRATED
#define SOIL_SENSOR_CALIBRATED     1U
#endif
#ifndef SOIL_ADC_DRY
#define SOIL_ADC_DRY            1939U
#endif
#ifndef SOIL_ADC_WET
#define SOIL_ADC_WET            1600U
#endif
#define SOIL_ADC_MARGIN          300U

/* Dia chi 7-bit; 0 = tim PCF8574 (0x20..27) / PCF8574A (0x38..3F).
   Bus nay chi danh cho LCD. Co nhieu thiet bi: dat dia chi cu the. */
#define LCD_I2C_ADDRESS          0U
#define LCD_I2C_TIMEOUT_MS      10U
#if LCD_I2C_ADDRESS != 0U && \
    !((LCD_I2C_ADDRESS >= 0x20U && LCD_I2C_ADDRESS <= 0x27U) || \
      (LCD_I2C_ADDRESS >= 0x38U && LCD_I2C_ADDRESS <= 0x3FU))
#error "LCD_I2C_ADDRESS must be a 7-bit PCF8574/PCF8574A address"
#endif
/* Backpack pho bien: P0=RS, P1=RW, P2=EN, P3=BL, P4..7=D4..7. */
#define LCD_PCF_RS           0x01U
#define LCD_PCF_EN           0x04U
#define LCD_PCF_BACKLIGHT    0x08U
#define LCD_PCF_DATA_SHIFT      4U

#endif /* INC_APP_CONFIG_H_ */
