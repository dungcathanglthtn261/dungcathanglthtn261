#include "lcd16x02.h"
#include "app_config.h"
#include "i2c.h"

#include <stddef.h>

static uint8_t address7;
static bool ready;
volatile lcd_diagnostics_t g_lcd_diag;

static void record_error(HAL_StatusTypeDef status, uint8_t addr)
{
    g_lcd_diag.last_hal_status = status;
    g_lcd_diag.last_i2c_error = HAL_I2C_GetError(&hi2c2);
    g_lcd_diag.error_address7 = addr;
}

static bool probe(uint8_t addr)
{
    HAL_StatusTypeDef status = HAL_I2C_IsDeviceReady(&hi2c2, (uint16_t)(addr << 1),
                                                    1U, LCD_I2C_TIMEOUT_MS);
    g_lcd_diag.last_hal_status = status;
    if (status == HAL_OK)
    {
        uint8_t bit = (addr <= 0x27U) ? (uint8_t)(addr - 0x20U) :
                                      (uint8_t)(addr - 0x38U + 8U);
        g_lcd_diag.ack_mask |= 1UL << bit;
        g_lcd_diag.detected_address7 = addr;
        return true;
    }
    /* NACK khi quet la binh thuong. HAL F1 co the tra ERROR voi ErrorCode=0.
       BUSY/timeout/loi bus thi dung som va giu lai chan doan. */
    uint32_t error = HAL_I2C_GetError(&hi2c2);
    if (status != HAL_ERROR || (error & ~HAL_I2C_ERROR_AF) != 0U)
    {
        record_error(status, addr);
        g_lcd_diag.state = LCD_DIAG_IO_ERROR;
    }
    return false;
}

static bool write_nibble(uint8_t value, bool rs)
{
    /* RW luon LOW; chot du lieu tai canh xuong EN. */
    uint8_t data = (uint8_t)((value & 0x0FU) << LCD_PCF_DATA_SHIFT);
    data |= LCD_PCF_BACKLIGHT | (rs ? LCD_PCF_RS : 0U);
    uint8_t sequence[] = {data, (uint8_t)(data | LCD_PCF_EN), data};
    HAL_StatusTypeDef status = HAL_I2C_Master_Transmit(&hi2c2, (uint16_t)(address7 << 1),
                                                      sequence, sizeof sequence,
                                                      LCD_I2C_TIMEOUT_MS);
    g_lcd_diag.last_hal_status = status;
    if (status != HAL_OK)
    {
        record_error(status, address7);
        g_lcd_diag.state = LCD_DIAG_IO_ERROR;
        ready = false;
        return false;
    }
    /* I2C2 100 kHz: moi byte port mat >=90 us. EN HIGH mot byte;
       tu EN xuong den len ke tiep >=2 byte, du cho lenh LCD 37 us.
       Clear/Home can doi rieng. Khong phu thuoc DWT->CYCCNT de tranh ket. */
    return true;
}

static bool write_byte(uint8_t value, bool rs)
{
    return write_nibble((uint8_t)(value >> 4), rs) && write_nibble(value, rs);
}

void lcd16x02_init(void)
{
    ready = false;
    address7 = 0U;
    g_lcd_diag.init_attempts++;
    /* Thu lai sau loi bus: reset ngoai vi, khong phat xung GPIO len bus.
       Khong the giai phong SDA/SCL bi phan cung giu LOW bang cach nay. */
    if (g_lcd_diag.state == LCD_DIAG_IO_ERROR &&
        (g_lcd_diag.last_hal_status == HAL_BUSY ||
         (g_lcd_diag.last_i2c_error & ~HAL_I2C_ERROR_AF) != 0U))
    {
        HAL_StatusTypeDef status = i2c2_reinit();
        if (status != HAL_OK) { record_error(status, 0U); return; }
    }
    g_lcd_diag.state = LCD_DIAG_SCANNING;
    g_lcd_diag.ack_mask = 0U;
    g_lcd_diag.detected_address7 = 0U;

    HAL_Delay(50U);
    if (LCD_I2C_ADDRESS != 0U)
    {
        if (probe(LCD_I2C_ADDRESS))
        {
            address7 = LCD_I2C_ADDRESS;
        }
    }
    else
    {
        /* Chi tu chon khi bus co duy nhat mot expander trong cac dai nay. */
        for (uint8_t addr = 0x20U; addr <= 0x3FU; addr++)
        {
            if (addr > 0x27U && addr < 0x38U) { continue; }
            if (probe(addr))
            {
                if (address7 == 0U) { address7 = addr; }
            }
            if (g_lcd_diag.state == LCD_DIAG_IO_ERROR) { return; }
        }
    }
    if (g_lcd_diag.state == LCD_DIAG_IO_ERROR) { return; }
    if (address7 == 0U)
    {
        record_error((HAL_StatusTypeDef)g_lcd_diag.last_hal_status, 0U);
        g_lcd_diag.state = LCD_DIAG_NO_ACK;
        return;
    }
    if ((g_lcd_diag.ack_mask & (g_lcd_diag.ack_mask - 1U)) != 0U)
    {
        g_lcd_diag.detected_address7 = 0U; /* Khong tu chon mot trong nhieu ACK. */
        g_lcd_diag.state = LCD_DIAG_MULTIPLE_ACK;
        return;
    }
    g_lcd_diag.state = LCD_DIAG_INITIALIZING;

    if (!write_nibble(0x03U, false)) { return; }
    HAL_Delay(5U);
    if (!write_nibble(0x03U, false)) { return; }
    HAL_Delay(1U); /* >100 us, khong can cycle counter. */
    if (!write_nibble(0x03U, false)) { return; }
    HAL_Delay(1U);
    if (!write_nibble(0x02U, false) || !write_byte(0x28U, false) ||
        !write_byte(0x0CU, false) || !write_byte(0x06U, false) ||
        !write_byte(0x01U, false)) { return; }
    HAL_Delay(2U);
    ready = true;
    g_lcd_diag.state = LCD_DIAG_TX_READY;
}

bool lcd16x02_is_ready(void) { return ready; }
uint8_t lcd16x02_address(void) { return ready ? address7 : 0U; }

void lcd16x02_write_line(uint8_t row, const char *text)
{
    if (!ready || row > 1U)
    {
        return;
    }

    if (!write_byte((uint8_t)(0x80U | ((row == 0U) ? 0x00U : 0x40U)), false)) { return; }
    for (uint8_t column = 0U; column < 16U; column++)
    {
        char ch = (text != NULL) ? *text : '\0';
        if (ch != '\0') { text++; } else { text = NULL; }
        if (!write_byte((uint8_t)((ch != '\0') ? ch : ' '), true)) { return; }
    }
}
