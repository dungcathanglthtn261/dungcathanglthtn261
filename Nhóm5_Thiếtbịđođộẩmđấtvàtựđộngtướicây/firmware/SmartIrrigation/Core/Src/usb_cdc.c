#include "usb_cdc.h"
#include "stm32f1xx_hal.h"

#include <string.h>

/* Endpoint numbers */
#define EP_CTRL         0U
#define EP_CDC_IN       1U
#define EP_CDC_CMD      2U
#define EP_CDC_OUT      3U

/* Max packet sizes */
#define EP0_MPS         64U
#define EP_BULK_MPS     64U
#define EP_CMD_MPS      8U

/* PMA layout (512 bytes total: 0x000..0x1FF) */
#define PMA_BTABLE      0x000U
#define PMA_EP0_TX      0x040U
#define PMA_EP0_RX      0x080U
#define PMA_EP1_TX      0x0C0U
#define PMA_EP2_TX      0x100U
#define PMA_EP3_RX      0x110U

/* BL_SIZE=1 (32-byte block), NUM_BLOCK=1 => (1+1)*32 = 64 bytes */
#define PMA_RX_COUNT_64 ((1U << 15) | (1U << 10))

#define USB_CDC_TX_BUF_SIZE 96U

/* EPR register helpers */
#define USB_EPR(ep)     (*((volatile uint32_t *)(USB_BASE + ((uint32_t)(ep) * 4U))))
#define PMA_WORD(addr)  (*((volatile uint16_t *)(USB_PMAADDR + ((uint32_t)(addr) * 2U))))

#define BTABLE_TX_ADDR(ep)  PMA_WORD(PMA_BTABLE + ((uint32_t)(ep) * 8U) + 0U)
#define BTABLE_TX_CNT(ep)   PMA_WORD(PMA_BTABLE + ((uint32_t)(ep) * 8U) + 2U)
#define BTABLE_RX_ADDR(ep)  PMA_WORD(PMA_BTABLE + ((uint32_t)(ep) * 8U) + 4U)
#define BTABLE_RX_CNT(ep)   PMA_WORD(PMA_BTABLE + ((uint32_t)(ep) * 8U) + 6U)

#define EP_STAT_DISABLED    0x0000U
#define EP_STAT_STALL       0x0001U
#define EP_STAT_NAK         0x0002U
#define EP_STAT_VALID       0x0003U

/* USB standard descriptors */
static const uint8_t dev_desc[18] = {
    18U,        /* bLength */
    0x01U,      /* bDescriptorType: Device */
    0x00U, 0x02U, /* bcdUSB: 2.00 */
    0x02U,      /* bDeviceClass: CDC */
    0x02U,      /* bDeviceSubClass: ACM */
    0x00U,      /* bDeviceProtocol */
    EP0_MPS,    /* bMaxPacketSize0 */
    0x83U, 0x04U, /* idVendor: 0x0483 (STMicroelectronics) */
    0x40U, 0x57U, /* idProduct: 0x5740 (Virtual COM Port) */
    0x00U, 0x02U, /* bcdDevice: 2.00 */
    0x01U,      /* iManufacturer */
    0x02U,      /* iProduct */
    0x03U,      /* iSerialNumber */
    0x01U       /* bNumConfigurations */
};

static const uint8_t cfg_desc[67] = {
    /* Configuration Descriptor */
    9U, 0x02U, 67U, 0x00U, 2U, 1U, 0U, 0xC0U, 50U,
    /* Interface 0: CDC Control */
    9U, 0x04U, 0U, 0U, 1U, 0x02U, 0x02U, 0x01U, 0U,
    /* Header Functional Descriptor */
    5U, 0x24U, 0x00U, 0x10U, 0x01U,
    /* Call Management Functional Descriptor */
    5U, 0x24U, 0x01U, 0x00U, 0x01U,
    /* ACM Functional Descriptor (supports line coding & control line state) */
    4U, 0x24U, 0x02U, 0x02U,
    /* Union Functional Descriptor */
    5U, 0x24U, 0x06U, 0x00U, 0x01U,
    /* Endpoint 2 IN (Interrupt) */
    7U, 0x05U, 0x82U, 0x03U, EP_CMD_MPS, 0x00U, 16U,
    /* Interface 1: CDC Data */
    9U, 0x04U, 1U, 0U, 2U, 0x0AU, 0x00U, 0x00U, 0U,
    /* Endpoint 3 OUT (Bulk) */
    7U, 0x05U, 0x03U, 0x02U, EP_BULK_MPS, 0x00U, 0U,
    /* Endpoint 1 IN (Bulk) */
    7U, 0x05U, 0x81U, 0x02U, EP_BULK_MPS, 0x00U, 0U
};

static const uint8_t str_lang[4] = { 4U, 0x03U, 0x09U, 0x04U };
static const uint8_t str_mfg[24] = {
    24U, 0x03U,
    'H',0,'C',0,'M',0,'U',0,'T',0,' ',0,'L',0,'T',0,'H',0,'T',0,'N',0
};
static const uint8_t str_prod[50] = {
    50U, 0x03U,
    'S',0,'m',0,'a',0,'r',0,'t',0,'I',0,'r',0,'r',0,'i',0,'g',0,'a',0,'t',0,'i',0,'o',0,'n',0,
    ' ',0,'U',0,'S',0,'B',0,'-',0,'U',0,'A',0,'R',0,'T',0
};
static const uint8_t str_ser[10] = { 10U, 0x03U, '0',0,'0',0,'0',0,'1',0 };

/* USB CDC state */
static usb_cdc_rx_callback_t s_rx_cb = NULL;
static volatile bool s_configured = false;
static uint8_t s_pending_addr = 0U;
static uint8_t s_line_coding[7] = { 0x00U, 0xC2U, 0x01U, 0x00U, 0x00U, 0x00U, 0x08U }; /* 115200 8N1 */

static const uint8_t *s_ep0_tx_ptr = NULL;
static uint16_t s_ep0_tx_rem = 0U;
static bool s_ep0_need_zlp = false;
static bool s_ep0_wait_line_coding = false;
static uint8_t s_ep0_status_buf[2];
static uint8_t s_ep0_cfg_buf[1];

static uint8_t s_tx_buf[USB_CDC_TX_BUF_SIZE];
static volatile uint16_t s_tx_pos = 0U;
static volatile uint16_t s_tx_len = 0U;
static volatile bool s_tx_busy = false;
static volatile bool s_tx_need_zlp = false;

static void pma_write(uint16_t pma_addr, const uint8_t *src, uint16_t len)
{
    uint16_t words = (uint16_t)((len + 1U) / 2U);
    for (uint16_t i = 0U; i < words; i++)
    {
        uint16_t lo = src[i * 2U];
        uint16_t hi = ((i * 2U + 1U) < len) ? src[i * 2U + 1U] : 0U;
        PMA_WORD(pma_addr + (i * 2U)) = (uint16_t)(lo | (hi << 8));
    }
}

static void pma_read(uint16_t pma_addr, uint8_t *dst, uint16_t len)
{
    uint16_t words = (uint16_t)((len + 1U) / 2U);
    for (uint16_t i = 0U; i < words; i++)
    {
        uint16_t val = PMA_WORD(pma_addr + (i * 2U));
        dst[i * 2U] = (uint8_t)(val & 0xFFU);
        if ((i * 2U + 1U) < len)
        {
            dst[i * 2U + 1U] = (uint8_t)(val >> 8);
        }
    }
}

static void ep_set_stat_rx(uint8_t ep, uint16_t stat)
{
    uint32_t reg = USB_EPR(ep);
    uint32_t val = (reg & USB_EPREG_MASK) | USB_EP_CTR_RX | USB_EP_CTR_TX;
    val ^= ((uint32_t)stat << 12) & USB_EPRX_STAT;
    val |= (reg & USB_EPRX_STAT) ^ (((uint32_t)stat << 12) & USB_EPRX_STAT);
    /* Direct toggle: write 1 to bits that differ from current state */
    USB_EPR(ep) = (reg & USB_EPREG_MASK) | USB_EP_CTR_RX | USB_EP_CTR_TX
                | ((reg ^ ((uint32_t)stat << 12)) & USB_EPRX_STAT);
    (void)val;
}

static void ep_set_stat_tx(uint8_t ep, uint16_t stat)
{
    uint32_t reg = USB_EPR(ep);
    USB_EPR(ep) = (reg & USB_EPREG_MASK) | USB_EP_CTR_RX | USB_EP_CTR_TX
                | ((reg ^ ((uint32_t)stat << 4)) & USB_EPTX_STAT);
}

static void ep_clear_ctr_rx(uint8_t ep)
{
    uint32_t reg = USB_EPR(ep);
    USB_EPR(ep) = (reg & USB_EPREG_MASK & ~USB_EP_CTR_RX) | USB_EP_CTR_TX;
}

static void ep_clear_ctr_tx(uint8_t ep)
{
    uint32_t reg = USB_EPR(ep);
    USB_EPR(ep) = (reg & USB_EPREG_MASK & ~USB_EP_CTR_TX) | USB_EP_CTR_RX;
}

static void ep_configure(uint8_t ep, uint32_t ep_type, uint8_t addr)
{
    uint32_t reg = USB_EPR(ep);
    uint32_t dtog = reg & (USB_EP_DTOG_RX | USB_EP_DTOG_TX);
    USB_EPR(ep) = ep_type | (addr & USB_EPADDR_FIELD) | USB_EP_CTR_RX | USB_EP_CTR_TX | dtog;
}

static void ep0_send_next(void)
{
    uint16_t chunk = (s_ep0_tx_rem > EP0_MPS) ? EP0_MPS : s_ep0_tx_rem;
    if ((chunk > 0U) && (s_ep0_tx_ptr != NULL))
    {
        pma_write(PMA_EP0_TX, s_ep0_tx_ptr, chunk);
        s_ep0_tx_ptr += chunk;
        s_ep0_tx_rem -= chunk;
        BTABLE_TX_CNT(EP_CTRL) = chunk;
        ep_set_stat_tx(EP_CTRL, EP_STAT_VALID);
    }
    else if (s_ep0_need_zlp)
    {
        s_ep0_need_zlp = false;
        BTABLE_TX_CNT(EP_CTRL) = 0U;
        ep_set_stat_tx(EP_CTRL, EP_STAT_VALID);
    }
    else
    {
        ep_set_stat_rx(EP_CTRL, EP_STAT_VALID);
    }
}

static void ep0_start_in(const uint8_t *data, uint16_t total_len, uint16_t req_len)
{
    uint16_t send_len = (req_len < total_len) ? req_len : total_len;
    s_ep0_tx_ptr = data;
    s_ep0_tx_rem = send_len;
    s_ep0_need_zlp = (send_len < req_len) && ((send_len % EP0_MPS) == 0U);
    ep0_send_next();
}

static void ep0_send_zlp(void)
{
    s_ep0_tx_ptr = NULL;
    s_ep0_tx_rem = 0U;
    s_ep0_need_zlp = false;
    BTABLE_TX_CNT(EP_CTRL) = 0U;
    ep_set_stat_tx(EP_CTRL, EP_STAT_VALID);
}

static void ep0_stall(void)
{
    ep_set_stat_tx(EP_CTRL, EP_STAT_STALL);
    ep_set_stat_rx(EP_CTRL, EP_STAT_STALL);
}

static void ep1_send_next(void)
{
    uint16_t rem = s_tx_len - s_tx_pos;
    if (rem > 0U)
    {
        uint16_t chunk = (rem > EP_BULK_MPS) ? EP_BULK_MPS : rem;
        pma_write(PMA_EP1_TX, &s_tx_buf[s_tx_pos], chunk);
        s_tx_pos += chunk;
        BTABLE_TX_CNT(EP_CDC_IN) = chunk;
        ep_set_stat_tx(EP_CDC_IN, EP_STAT_VALID);
    }
    else if (s_tx_need_zlp)
    {
        s_tx_need_zlp = false;
        BTABLE_TX_CNT(EP_CDC_IN) = 0U;
        ep_set_stat_tx(EP_CDC_IN, EP_STAT_VALID);
    }
    else
    {
        s_tx_busy = false;
    }
}

static void handle_setup(const uint8_t *setup)
{
    uint8_t bmRequestType = setup[0];
    uint8_t bRequest = setup[1];
    uint16_t wValue = (uint16_t)setup[2] | ((uint16_t)setup[3] << 8);
    uint16_t wLength = (uint16_t)setup[6] | ((uint16_t)setup[7] << 8);

    s_ep0_wait_line_coding = false;

    /* CDC Class-Specific Requests (bmRequestType[6:5] == 01) */
    if ((bmRequestType & 0x60U) == 0x20U)
    {
        switch (bRequest)
        {
            case 0x20U: /* SET_LINE_CODING */
                s_ep0_wait_line_coding = true;
                ep_set_stat_rx(EP_CTRL, EP_STAT_VALID);
                return;
            case 0x21U: /* GET_LINE_CODING */
                ep0_start_in(s_line_coding, sizeof(s_line_coding), wLength);
                return;
            case 0x22U: /* SET_CONTROL_LINE_STATE */
                ep0_send_zlp();
                return;
            default:
                ep0_stall();
                return;
        }
    }

    /* Standard Device/Interface/Endpoint Requests */
    switch (bRequest)
    {
        case 0x00U: /* GET_STATUS */
            s_ep0_status_buf[0] = 0U;
            s_ep0_status_buf[1] = 0U;
            ep0_start_in(s_ep0_status_buf, 2U, wLength);
            break;

        case 0x01U: /* CLEAR_FEATURE */
        case 0x03U: /* SET_FEATURE */
            ep0_send_zlp();
            break;

        case 0x05U: /* SET_ADDRESS */
            s_pending_addr = (uint8_t)(wValue & 0x7FU);
            ep0_send_zlp();
            break;

        case 0x06U: /* GET_DESCRIPTOR */
        {
            uint8_t desc_type = (uint8_t)(wValue >> 8);
            uint8_t desc_idx = (uint8_t)(wValue & 0xFFU);
            if (desc_type == 0x01U)
            {
                ep0_start_in(dev_desc, sizeof(dev_desc), wLength);
            }
            else if (desc_type == 0x02U)
            {
                ep0_start_in(cfg_desc, sizeof(cfg_desc), wLength);
            }
            else if (desc_type == 0x03U)
            {
                if (desc_idx == 0U)      ep0_start_in(str_lang, sizeof(str_lang), wLength);
                else if (desc_idx == 1U) ep0_start_in(str_mfg, sizeof(str_mfg), wLength);
                else if (desc_idx == 2U) ep0_start_in(str_prod, sizeof(str_prod), wLength);
                else if (desc_idx == 3U) ep0_start_in(str_ser, sizeof(str_ser), wLength);
                else                     ep0_stall();
            }
            else
            {
                ep0_stall();
            }
            break;
        }

        case 0x08U: /* GET_CONFIGURATION */
            s_ep0_cfg_buf[0] = s_configured ? 1U : 0U;
            ep0_start_in(s_ep0_cfg_buf, 1U, wLength);
            break;

        case 0x09U: /* SET_CONFIGURATION */
            s_configured = ((wValue & 0xFFU) != 0U);
            if (s_configured)
            {
                ep_set_stat_rx(EP_CDC_OUT, EP_STAT_VALID);
                ep_set_stat_tx(EP_CDC_IN, EP_STAT_NAK);
                ep_set_stat_tx(EP_CDC_CMD, EP_STAT_NAK);
            }
            else
            {
                s_tx_busy = false;
            }
            ep0_send_zlp();
            break;

        case 0x0BU: /* SET_INTERFACE */
            ep0_send_zlp();
            break;

        default:
            ep0_stall();
            break;
    }
}

static void usb_reset(void)
{
    s_configured = false;
    s_pending_addr = 0U;
    s_ep0_tx_ptr = NULL;
    s_ep0_tx_rem = 0U;
    s_ep0_need_zlp = false;
    s_ep0_wait_line_coding = false;
    s_tx_busy = false;
    s_tx_pos = 0U;
    s_tx_len = 0U;
    s_tx_need_zlp = false;

    USB->BTABLE = PMA_BTABLE;

    /* EP0 Control */
    BTABLE_TX_ADDR(EP_CTRL) = PMA_EP0_TX;
    BTABLE_TX_CNT(EP_CTRL)  = 0U;
    BTABLE_RX_ADDR(EP_CTRL) = PMA_EP0_RX;
    BTABLE_RX_CNT(EP_CTRL)  = PMA_RX_COUNT_64;
    ep_configure(EP_CTRL, USB_EP_CONTROL, EP_CTRL);
    ep_set_stat_tx(EP_CTRL, EP_STAT_NAK);
    ep_set_stat_rx(EP_CTRL, EP_STAT_VALID);

    /* EP1 Bulk IN (CDC Data) */
    BTABLE_TX_ADDR(EP_CDC_IN) = PMA_EP1_TX;
    BTABLE_TX_CNT(EP_CDC_IN)  = 0U;
    ep_configure(EP_CDC_IN, USB_EP_BULK, EP_CDC_IN);
    ep_set_stat_tx(EP_CDC_IN, EP_STAT_NAK);
    ep_set_stat_rx(EP_CDC_IN, EP_STAT_DISABLED);

    /* EP2 Interrupt IN (CDC Notification) */
    BTABLE_TX_ADDR(EP_CDC_CMD) = PMA_EP2_TX;
    BTABLE_TX_CNT(EP_CDC_CMD)  = 0U;
    ep_configure(EP_CDC_CMD, USB_EP_INTERRUPT, EP_CDC_CMD);
    ep_set_stat_tx(EP_CDC_CMD, EP_STAT_NAK);
    ep_set_stat_rx(EP_CDC_CMD, EP_STAT_DISABLED);

    /* EP3 Bulk OUT (CDC Data) */
    BTABLE_RX_ADDR(EP_CDC_OUT) = PMA_EP3_RX;
    BTABLE_RX_CNT(EP_CDC_OUT)  = PMA_RX_COUNT_64;
    ep_configure(EP_CDC_OUT, USB_EP_BULK, EP_CDC_OUT);
    ep_set_stat_tx(EP_CDC_OUT, EP_STAT_DISABLED);
    ep_set_stat_rx(EP_CDC_OUT, EP_STAT_NAK);

    USB->DADDR = USB_DADDR_EF;
}

void usb_cdc_init(usb_cdc_rx_callback_t rx_cb)
{
    s_rx_cb = rx_cb;

    /* Pulse PA12 (USB D+) low briefly so the host re-enumerates after MCU reset. */
    __HAL_RCC_GPIOA_CLK_ENABLE();
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin = GPIO_PIN_12;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOA, &gpio);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_12, GPIO_PIN_RESET);
    HAL_Delay(5);
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &gpio);

    __HAL_RCC_USB_CLK_ENABLE();

    /* Power up USB analog transceiver, then release force-reset after tSTARTUP. */
    USB->CNTR = USB_CNTR_FRES;
    HAL_Delay(1);
    USB->CNTR = 0U;
    USB->ISTR = 0U;
    USB->CNTR = USB_CNTR_CTRM | USB_CNTR_RESETM;

    /* Priority >= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY (5) for FreeRTOS API in RX callback. */
    HAL_NVIC_SetPriority(USB_LP_CAN1_RX0_IRQn, 6, 0);
    HAL_NVIC_EnableIRQ(USB_LP_CAN1_RX0_IRQn);
}

bool usb_cdc_is_ready(void)
{
    return s_configured;
}

bool usb_cdc_transmit(const uint8_t *data, uint16_t len)
{
    if (!s_configured || (data == NULL) || (len == 0U) || (len > USB_CDC_TX_BUF_SIZE))
    {
        return false;
    }

    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    if (s_tx_busy)
    {
        if (!primask) { __enable_irq(); }
        return false;
    }
    memcpy(s_tx_buf, data, len);
    s_tx_pos = 0U;
    s_tx_len = len;
    s_tx_need_zlp = ((len % EP_BULK_MPS) == 0U);
    s_tx_busy = true;
    ep1_send_next();
    if (!primask) { __enable_irq(); }
    return true;
}

void usb_cdc_irq_handler(void)
{
    uint16_t istr = USB->ISTR;

    if ((istr & USB_ISTR_RESET) != 0U)
    {
        USB->ISTR = (uint16_t)(~USB_ISTR_RESET);
        usb_reset();
    }

    while ((USB->ISTR & USB_ISTR_CTR) != 0U)
    {
        uint8_t ep = (uint8_t)(USB->ISTR & USB_ISTR_EP_ID);
        uint32_t epr = USB_EPR(ep);

        if (ep == EP_CTRL)
        {
            if ((epr & USB_EP_CTR_RX) != 0U)
            {
                uint16_t len = BTABLE_RX_CNT(EP_CTRL) & 0x03FFU;
                uint8_t buf[EP0_MPS];
                if (len > EP0_MPS) { len = EP0_MPS; }
                if (len > 0U) { pma_read(PMA_EP0_RX, buf, len); }
                ep_clear_ctr_rx(EP_CTRL);

                if ((epr & USB_EP_SETUP) != 0U)
                {
                    if (len >= 8U) { handle_setup(buf); }
                }
                else if (s_ep0_wait_line_coding)
                {
                    s_ep0_wait_line_coding = false;
                    if (len == sizeof(s_line_coding))
                    {
                        memcpy(s_line_coding, buf, sizeof(s_line_coding));
                    }
                    ep0_send_zlp();
                }
                else
                {
                    /* Status OUT stage complete */
                    ep_set_stat_rx(EP_CTRL, EP_STAT_VALID);
                }
            }
            if ((USB_EPR(EP_CTRL) & USB_EP_CTR_TX) != 0U)
            {
                ep_clear_ctr_tx(EP_CTRL);
                if (s_pending_addr != 0U)
                {
                    USB->DADDR = USB_DADDR_EF | s_pending_addr;
                    s_pending_addr = 0U;
                }
                else
                {
                    ep0_send_next();
                }
            }
        }
        else if (ep == EP_CDC_IN)
        {
            ep_clear_ctr_tx(EP_CDC_IN);
            ep1_send_next();
        }
        else if (ep == EP_CDC_OUT)
        {
            uint16_t len = BTABLE_RX_CNT(EP_CDC_OUT) & 0x03FFU;
            uint8_t buf[EP_BULK_MPS];
            if (len > EP_BULK_MPS) { len = EP_BULK_MPS; }
            if (len > 0U) { pma_read(PMA_EP3_RX, buf, len); }
            ep_clear_ctr_rx(EP_CDC_OUT);
            ep_set_stat_rx(EP_CDC_OUT, EP_STAT_VALID);
            if ((len > 0U) && (s_rx_cb != NULL))
            {
                s_rx_cb(buf, len);
            }
        }
        else
        {
            if ((epr & USB_EP_CTR_RX) != 0U) { ep_clear_ctr_rx(ep); }
            if ((epr & USB_EP_CTR_TX) != 0U) { ep_clear_ctr_tx(ep); }
        }
    }
}
