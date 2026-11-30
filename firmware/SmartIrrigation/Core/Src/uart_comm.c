#include "uart_comm.h"
#include "usb_cdc.h"
#include "app_config.h"
#include "input_events.h"

#include <stdio.h>
#include <stddef.h>

#define UART_TX_BUFFER_SIZE 96U

static const char *const MODE_NAME[] = { "AUTO", "MANUAL", "IDLE", "ERROR" };   /* theo thu tu system_mode_t */

static char tx_buffer[UART_TX_BUFFER_SIZE];

/* Lenh 1 ky tu: m = MODE, p = PUMP, + = UP, - = DOWN. */
static void uart_comm_handle_rx_byte(uint8_t byte)
{
    switch (byte)
    {
        case 'm': case 'M': (void)input_events_post(BUTTON_MODE); break;
        case 'p': case 'P': (void)input_events_post(BUTTON_PUMP); break;
        case '+':           (void)input_events_post(BUTTON_UP); break;
        case '-':           (void)input_events_post(BUTTON_DOWN); break;
        default:                                               break;
    }
}

static void uart_comm_on_usb_rx(const uint8_t *data, uint16_t len)
{
    if (data == NULL)
    {
        return;
    }
    for (uint16_t i = 0U; i < len; i++)
    {
        uart_comm_handle_rx_byte(data[i]);
    }
}

void uart_comm_init(void)
{
    usb_cdc_init(uart_comm_on_usb_rx);
}

void uart_comm_send_status(const system_data_t *data)
{
    if ((data == NULL) || !usb_cdc_is_ready())
    {
        return;
    }

    char soil_text[8];
    if (data->sensor_valid)
    {
        snprintf(soil_text, sizeof soil_text, "%u%%", (unsigned int)data->soil_percent);
    }
    else
    {
        snprintf(soil_text, sizeof soil_text, "%s", SOIL_SENSOR_CALIBRATED ? "ERR" : "CALIB");
    }
    int length = snprintf(
        tx_buffer,
        sizeof(tx_buffer),
        "SOIL:%s ADC:%u ADC_OK:%u SET:%u%% MODE:%s PUMP:%s LCD:0x%02X\r\n",
        soil_text,
        (unsigned int)data->soil_raw,
        (unsigned int)data->adc_valid,
        (unsigned int)data->setpoint_percent,
        MODE_NAME[data->mode],
        data->pump_on ? "ON" : "OFF",
        (unsigned int)data->lcd_address
    );

    if ((length <= 0) || ((size_t)length >= sizeof(tx_buffer)))
    {
        return;
    }

    (void)usb_cdc_transmit((const uint8_t *)tx_buffer, (uint16_t)length);
}
