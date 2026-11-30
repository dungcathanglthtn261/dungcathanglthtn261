/*
 * lcd16x02.h
 *
 *  Created on: Nov 6, 2026
 *      Author: user
 */

#ifndef INC_LCD16X02_H_
#define INC_LCD16X02_H_

#include <stdint.h>
#include <stdbool.h>

typedef enum
{
    LCD_DIAG_OFFLINE = 0, LCD_DIAG_SCANNING, LCD_DIAG_NO_ACK,
    LCD_DIAG_MULTIPLE_ACK, LCD_DIAG_INITIALIZING, LCD_DIAG_TX_READY,
    LCD_DIAG_IO_ERROR
} lcd_diag_state_t;

typedef struct
{
    uint32_t state;
    uint32_t init_attempts;
    uint32_t ack_mask; /* bit 0..7: 0x20..27; bit 8..15: 0x38..3F */
    uint32_t detected_address7; /* ACK gan nhat; van giu neu init/TX that bai */
    uint32_t last_hal_status;
    uint32_t last_i2c_error; /* loi gan nhat; giu qua lan ket noi lai thanh cong */
    uint32_t error_address7;
} lcd_diagnostics_t;

extern volatile lcd_diagnostics_t g_lcd_diag;

void lcd16x02_init(void);
bool lcd16x02_is_ready(void); /* Chi xac nhan HAL TX, khong xac nhan hien thi. */
uint8_t lcd16x02_address(void); /* 7-bit, 0 = chua san sang. */

/* row = 0 hoac 1.
   Hien thi toi da 16 ky tu, bu khoang trang phan con lai. */
void lcd16x02_write_line(uint8_t row, const char *text);

#endif /* INC_LCD16X02_H_ */
