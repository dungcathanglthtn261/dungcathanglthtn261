#ifndef INC_USB_CDC_H_
#define INC_USB_CDC_H_

#include <stdbool.h>
#include <stdint.h>

typedef void (*usb_cdc_rx_callback_t)(const uint8_t *data, uint16_t len);

/* Initialize STM32F103 USB FS peripheral as CDC ACM Virtual COM Port (PA11/PA12). */
void usb_cdc_init(usb_cdc_rx_callback_t rx_cb);

/* Returns true once the USB host has configured the CDC device. */
bool usb_cdc_is_ready(void);

/* Non-blocking transmit over CDC Bulk IN endpoint. Returns true if accepted. */
bool usb_cdc_transmit(const uint8_t *data, uint16_t len);

/* Call from USB_LP_CAN1_RX0_IRQHandler(). */
void usb_cdc_irq_handler(void);

#endif /* INC_USB_CDC_H_ */
