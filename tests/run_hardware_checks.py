"""Execute real application C on an emulated ARM CPU with HAL/queue test doubles.

Requires Python unicorn and arm-none-eabi-gcc (pass --gcc /path/to/executable).
These checks do not model the physical bus, an LCD panel, or FreeRTOS scheduling.
"""
import argparse
from pathlib import Path
import struct
import subprocess
import tempfile

from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_MODE_MCLASS, UC_HOOK_MEM_READ
from unicorn.arm_const import UC_ARM_REG_SP, UC_ARM_REG_LR, UC_ARM_REG_R0

MOCK = r'''
#ifndef TEST_MAIN_H
#define TEST_MAIN_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
typedef enum { HAL_OK, HAL_ERROR, HAL_BUSY, HAL_TIMEOUT } HAL_StatusTypeDef;
#define HAL_I2C_ERROR_AF 4U
#define HAL_I2C_ERROR_TIMEOUT 32U
typedef struct { void *Instance; } ADC_HandleTypeDef;
typedef struct { int unused; } I2C_HandleTypeDef;
extern ADC_HandleTypeDef hadc1;
extern I2C_HandleTypeDef hi2c2;
extern uint32_t SystemCoreClock, mock_isr, mock_yield;
#define ADC1 ((void *)1)
typedef struct { volatile uint32_t CTRL, CYCCNT; } TestDWT;
typedef struct { volatile uint32_t DEMCR; } TestDebug;
#define DWT ((TestDWT *)0x2001F000)
#define CoreDebug ((TestDebug *)0x2001F010)
#define CoreDebug_DEMCR_TRCENA_Msk 1U
#define DWT_CTRL_CYCCNTENA_Msk 1U
HAL_StatusTypeDef HAL_ADCEx_Calibration_Start(ADC_HandleTypeDef *a);
HAL_StatusTypeDef HAL_ADC_Start(ADC_HandleTypeDef *a);
HAL_StatusTypeDef HAL_ADC_Stop(ADC_HandleTypeDef *a);
HAL_StatusTypeDef HAL_ADC_PollForConversion(ADC_HandleTypeDef *a, uint32_t t);
uint32_t HAL_ADC_GetValue(ADC_HandleTypeDef *a);
HAL_StatusTypeDef HAL_I2C_Master_Transmit(I2C_HandleTypeDef *i, uint16_t a, uint8_t *p, uint16_t n, uint32_t t);
HAL_StatusTypeDef HAL_I2C_IsDeviceReady(I2C_HandleTypeDef *i, uint16_t a, uint32_t n, uint32_t t);
uint32_t HAL_I2C_GetError(I2C_HandleTypeDef *i);
HAL_StatusTypeDef i2c2_reinit(void);
void HAL_Delay(uint32_t t);
uint32_t HAL_GetTick(void);
void Error_Handler(void);
typedef struct { int unused; } GPIO_TypeDef;
typedef enum { GPIO_PIN_RESET = 0, GPIO_PIN_SET } GPIO_PinState;
typedef struct { uint32_t Pin, Mode, Pull, Speed; } GPIO_InitTypeDef;
#define GPIOA ((GPIO_TypeDef *)1)
#define GPIOB ((GPIO_TypeDef *)2)
#define RELAY_GPIO_Port GPIOA
#define RELAY_Pin (1U << 4)
#define BTN_MODE_Pin (1U << 5)
#define BTN_UP_Pin (1U << 6)
#define BTN_DOWN_Pin (1U << 7)
#define BTN_PUMP_Pin (1U << 8)
#define GPIO_MODE_OUTPUT_PP 1U
#define GPIO_MODE_INPUT 2U
#define GPIO_NOPULL 0U
#define GPIO_PULLUP 1U
#define GPIO_SPEED_FREQ_LOW 0U
#define __HAL_RCC_GPIOD_CLK_ENABLE() ((void)0)
#define __HAL_RCC_GPIOA_CLK_ENABLE() ((void)0)
#define __HAL_RCC_GPIOB_CLK_ENABLE() ((void)0)
void HAL_GPIO_WritePin(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState state);
void HAL_GPIO_Init(GPIO_TypeDef *port, GPIO_InitTypeDef *init);
void MX_GPIO_Init(void);
#define __get_IPSR() mock_isr
typedef int BaseType_t;
typedef void *QueueHandle_t;
#define pdFALSE 0
#define pdPASS 1
#define portYIELD_FROM_ISR(wake) (mock_yield += (wake))
QueueHandle_t xQueueCreate(unsigned n, unsigned size);
BaseType_t xQueueSend(QueueHandle_t q, const void *item, unsigned timeout);
BaseType_t xQueueSendFromISR(QueueHandle_t q, const void *item, BaseType_t *wake);
BaseType_t xQueueReceive(QueueHandle_t q, void *item, unsigned timeout);
#endif
'''

HARNESS = r'''
#include "main.h"
#include "app_config.h"
#include "soil_sensor.h"
#include "lcd16x02.h"
#include "input_events.h"
#include "irrigation_control.h"
#include "relay_pump.h"
#include "soil_calibration.h"
#include <string.h>
#define CHECK(x) do { if (!(x)) return __LINE__; } while (0)
ADC_HandleTypeDef hadc1 = { ADC1 };
I2C_HandleTypeDef hi2c2;
uint32_t SystemCoreClock = 1000000U, mock_isr, mock_yield;
static uint32_t raw, reads, writes, probes, isr_calls;
static uint32_t i2c_error, recoveries, delay_ms;
static uint8_t devices[128], sent[160][3];
static bool fail_tx, fail_adc, fail_cal, fail_poll, fail_stop;
static uint32_t now_ms, gpio_writes;
static GPIO_PinState relay_level;
static bool relay_low_before_output;
#define pump relay_pump_is_on()
static bool bus_busy, fail_reinit;
static button_id_t fifo[32];
static unsigned head, tail, count;
void Error_Handler(void) { while (1) {} }
void HAL_Delay(uint32_t t) { delay_ms += t; }
uint32_t HAL_GetTick(void) { return now_ms; }
void HAL_GPIO_WritePin(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState state)
{ if(port == RELAY_GPIO_Port && pin == RELAY_Pin) { relay_level=state; gpio_writes++; } }
void HAL_GPIO_Init(GPIO_TypeDef *port, GPIO_InitTypeDef *init)
{
    if(port == RELAY_GPIO_Port && init->Pin == RELAY_Pin)
        relay_low_before_output = gpio_writes && relay_level == GPIO_PIN_RESET &&
                                  init->Mode == GPIO_MODE_OUTPUT_PP;
}
uint32_t HAL_I2C_GetError(I2C_HandleTypeDef *i) { return i2c_error; }
HAL_StatusTypeDef i2c2_reinit(void)
{
    recoveries++;
    if (fail_reinit) return HAL_ERROR;
    bus_busy=false; i2c_error=0; return HAL_OK;
}
HAL_StatusTypeDef HAL_ADCEx_Calibration_Start(ADC_HandleTypeDef *a) { return fail_cal ? HAL_ERROR : HAL_OK; }
HAL_StatusTypeDef HAL_ADC_Start(ADC_HandleTypeDef *a) { return fail_adc ? HAL_ERROR : HAL_OK; }
HAL_StatusTypeDef HAL_ADC_Stop(ADC_HandleTypeDef *a) { return fail_stop ? HAL_ERROR : HAL_OK; }
HAL_StatusTypeDef HAL_ADC_PollForConversion(ADC_HandleTypeDef *a, uint32_t t) { return fail_poll ? HAL_ERROR : HAL_OK; }
uint32_t HAL_ADC_GetValue(ADC_HandleTypeDef *a) { reads++; return raw; }
HAL_StatusTypeDef HAL_I2C_IsDeviceReady(I2C_HandleTypeDef *i, uint16_t a, uint32_t n, uint32_t t)
{
    probes++;
    if (bus_busy) { i2c_error=HAL_I2C_ERROR_TIMEOUT; return HAL_BUSY; }
    i2c_error=0; /* HAL F1 NACK khi scan co the ErrorCode=0. */
    if ((a & 1U) || n != 1 || t != LCD_I2C_TIMEOUT_MS) return HAL_ERROR;
    return devices[a >> 1] ? HAL_OK : HAL_ERROR;
}
HAL_StatusTypeDef HAL_I2C_Master_Transmit(I2C_HandleTypeDef *i, uint16_t a, uint8_t *p, uint16_t n, uint32_t t)
{
    if (fail_tx || n != 3U || writes >= 160U || (a & 1U) || !devices[a >> 1])
    { i2c_error=HAL_I2C_ERROR_AF; return HAL_ERROR; }
    i2c_error=0;
    for (unsigned j=0; j<3; j++) sent[writes][j]=p[j];
    writes++; return HAL_OK;
}
QueueHandle_t xQueueCreate(unsigned n, unsigned size)
{ head=tail=count=0; return n == 32 && size == sizeof(button_id_t) ? fifo : NULL; }
BaseType_t xQueueSend(QueueHandle_t q, const void *item, unsigned timeout)
{ if(count==32) return 0; fifo[tail]=*(const button_id_t *)item; tail=(tail+1)%32; count++; return 1; }
BaseType_t xQueueSendFromISR(QueueHandle_t q, const void *item, BaseType_t *wake)
{ isr_calls++; *wake=1; return xQueueSend(q,item,0); }
BaseType_t xQueueReceive(QueueHandle_t q, void *item, unsigned timeout)
{ if(!count) return 0; *(button_id_t *)item=fifo[head]; head=(head+1)%32; count--; return 1; }

int check_sensor(void)
{
    uint16_t value=0; uint8_t p=99;
    raw=SOIL_ADC_DRY; soil_sensor_init();
    CHECK(soil_sensor_read_raw(&value) && value==raw && reads==8);
    CHECK(!soil_sensor_read_raw(NULL));
    CHECK(!soil_sensor_convert_percent(raw,NULL));
    if (SOIL_SENSOR_CALIBRATED)
    {
        CHECK(soil_sensor_convert_percent(SOIL_ADC_DRY,&p) && p==0);
        CHECK(soil_sensor_convert_percent(SOIL_ADC_WET,&p) && p==100);
        CHECK(soil_sensor_convert_percent((SOIL_ADC_DRY+SOIL_ADC_WET)/2,&p) && p>=49 && p<=50);
        CHECK(!soil_sensor_convert_percent(5000,&p));
        unsigned low=SOIL_ADC_DRY<SOIL_ADC_WET?SOIL_ADC_DRY:SOIL_ADC_WET;
        unsigned high=SOIL_ADC_DRY>SOIL_ADC_WET?SOIL_ADC_DRY:SOIL_ADC_WET;
        CHECK(!soil_sensor_convert_percent(low-301,&p));
        CHECK(!soil_sensor_convert_percent(high+301,&p));
        CHECK(soil_sensor_convert_percent(low-100,&p));
        CHECK(p==(SOIL_ADC_DRY<SOIL_ADC_WET?0:100));
    }
    else { CHECK(!soil_sensor_convert_percent(raw,&p) && p==99); }
    fail_adc=true; CHECK(!soil_sensor_read_raw(&value)); fail_adc=false;
    fail_poll=true; CHECK(!soil_sensor_read_raw(&value)); fail_poll=false;
    fail_stop=true; CHECK(!soil_sensor_read_raw(&value)); fail_stop=false;
    fail_cal=true; soil_sensor_init(); CHECK(!soil_sensor_read_raw(&value));
    return 0;
}

int check_lcd(void)
{
    lcd16x02_init(); CHECK(!lcd16x02_is_ready() && writes==0 && probes==16);
    CHECK(g_lcd_diag.state==LCD_DIAG_NO_ACK && g_lcd_diag.ack_mask==0);
    devices[0x27]=1; lcd16x02_init();
    CHECK(lcd16x02_is_ready() && lcd16x02_address()==0x27 && writes==12);
    CHECK(g_lcd_diag.state==LCD_DIAG_TX_READY && g_lcd_diag.detected_address7==0x27);
    CHECK(g_lcd_diag.ack_mask==0x80 && delay_ms>=59);
    CHECK(sent[0][0]==0x38 && sent[0][1]==0x3C && sent[0][2]==0x38);
    CHECK(sent[3][0]==0x28); /* switch to 4-bit */
    writes=0; lcd16x02_write_line(0,"A");
    CHECK(writes==34 && sent[0][0]==0x88 && sent[1][0]==0x08);
    CHECK(sent[2][0]==0x49 && sent[3][0]==0x19); /* character A */
    CHECK(sent[4][0]==0x29 && sent[5][0]==0x09); /* space padding */
    lcd16x02_write_line(2,"bad"); CHECK(writes==34);
    writes=0; lcd16x02_write_line(1,NULL); CHECK(writes==34 && sent[0][0]==0xC8);
    fail_tx=true; lcd16x02_write_line(0,"fail"); CHECK(!lcd16x02_is_ready() && !lcd16x02_address());
    CHECK(g_lcd_diag.detected_address7==0x27 && g_lcd_diag.last_i2c_error==HAL_I2C_ERROR_AF);
    CHECK(g_lcd_diag.state==LCD_DIAG_IO_ERROR && g_lcd_diag.error_address7==0x27);
    fail_tx=false; writes=0; lcd16x02_init(); CHECK(lcd16x02_is_ready());
    CHECK(g_lcd_diag.last_i2c_error==HAL_I2C_ERROR_AF); /* giu loi gan nhat */
    devices[0x27]=0; devices[0x3F]=1; writes=0; lcd16x02_init(); CHECK(lcd16x02_address()==0x3F);
    devices[0x27]=1; writes=0; lcd16x02_init(); CHECK(!lcd16x02_is_ready() && writes==0);
    CHECK(g_lcd_diag.state==LCD_DIAG_MULTIPLE_ACK && g_lcd_diag.ack_mask==0x8080);
    devices[0x27]=0; fail_tx=true; lcd16x02_init(); CHECK(!lcd16x02_is_ready());
    fail_tx=false; bus_busy=true; probes=0; lcd16x02_init();
    CHECK(g_lcd_diag.state==LCD_DIAG_IO_ERROR && probes==1);
    CHECK(g_lcd_diag.last_hal_status==HAL_BUSY && g_lcd_diag.last_i2c_error==HAL_I2C_ERROR_TIMEOUT);
    fail_reinit=true; lcd16x02_init(); CHECK(!lcd16x02_is_ready() && recoveries==1);
    fail_reinit=false; writes=0; lcd16x02_init();
    CHECK(lcd16x02_is_ready() && recoveries==2);
    devices[0x3F]=0;
    for (unsigned bit=0; bit<16; bit++)
    {
        unsigned addr=bit<8?0x20+bit:0x38+bit-8;
        devices[addr]=1; writes=probes=0; lcd16x02_init();
        CHECK(lcd16x02_is_ready() && lcd16x02_address()==addr && probes==16);
        CHECK(g_lcd_diag.ack_mask==(1U<<bit));
        devices[addr]=0;
    }
    devices[0x27]=1; writes=0; lcd16x02_init();
    writes=0; lcd16x02_write_line(0,"0123456789abcdefEXTRA"); CHECK(writes==34);
    return 0;
}

int check_events(void)
{
    button_id_t b; input_events_init();
    CHECK(!input_events_post(BUTTON_COUNT) && !input_events_take(&b));
    CHECK(input_events_post(BUTTON_PUMP));
    mock_isr=1; CHECK(input_events_post(BUTTON_MODE)); mock_isr=0;
    CHECK(isr_calls==1 && mock_yield==1);
    system_data_t s={.setpoint_percent=60,.mode=MODE_AUTO,.sensor_valid=true,.soil_percent=90};
    CHECK(input_events_take(&b) && b==BUTTON_PUMP);
    irrigation_control_handle_button(&s,b);
    CHECK(input_events_take(&b) && b==BUTTON_MODE);
    irrigation_control_handle_button(&s,b); irrigation_control_update(&s);
    CHECK(s.mode==(SOIL_SENSOR_CALIBRATED ? MODE_MANUAL : MODE_IDLE) && !s.pump_on && !pump);
    CHECK(!input_events_take(&b));
    CHECK(input_events_post(BUTTON_MODE) && input_events_post(BUTTON_PUMP));
    s.mode=MODE_AUTO;
    while(input_events_take(&b)) irrigation_control_handle_button(&s,b);
    irrigation_control_update(&s);
    CHECK(s.mode==(SOIL_SENSOR_CALIBRATED ? MODE_MANUAL : MODE_IDLE));
    CHECK(pump==(bool)SOIL_SENSOR_CALIBRATED);
    for(unsigned i=0;i<32;i++) CHECK(input_events_post(BUTTON_UP));
    CHECK(!input_events_post(BUTTON_DOWN));
    while(input_events_take(&b)) CHECK(b==BUTTON_UP);
    return 0;
}

int check_relay(void)
{
    relay_level=GPIO_PIN_SET;
    MX_GPIO_Init(); CHECK(relay_low_before_output && relay_level==GPIO_PIN_RESET);
    relay_pump_set(true); CHECK(pump && relay_level==GPIO_PIN_SET);
    relay_pump_set(false); CHECK(!pump && relay_level==GPIO_PIN_RESET);
    relay_pump_set(true); relay_pump_init(); CHECK(!pump && relay_level==GPIO_PIN_RESET);
    return 0;
}

int check_control(void)
{
    system_data_t s={.setpoint_percent=60,.pump_on=true};
    irrigation_control_init(&s);
    CHECK(s.mode==MODE_IDLE && !s.pump_on && !pump && relay_level==GPIO_PIN_RESET);
    irrigation_control_update(&s); CHECK(s.mode==MODE_IDLE && !pump);
#if SOIL_SENSOR_CALIBRATED
    s.sensor_valid=true; s.soil_percent=54;
    irrigation_control_update(&s); CHECK(s.mode==MODE_AUTO && !pump);
    irrigation_control_update(&s); CHECK(s.pump_on && pump && relay_level==GPIO_PIN_SET);
    for(unsigned p=55;p<65;p++)
    { s.soil_percent=p; irrigation_control_update(&s); CHECK(pump); }
    s.soil_percent=65; irrigation_control_update(&s); CHECK(!pump);
    for(unsigned p=55;p<65;p++)
    { s.soil_percent=p; irrigation_control_update(&s); CHECK(!pump); }
    irrigation_control_handle_button(&s,BUTTON_PUMP); irrigation_control_update(&s); CHECK(!pump);
    s.soil_percent=54; irrigation_control_update(&s); CHECK(pump);
    s.sensor_valid=false; irrigation_control_update(&s);
    CHECK(s.mode==MODE_ERROR && !s.pump_on && !pump && relay_level==GPIO_PIN_RESET);
    s.sensor_valid=true; irrigation_control_update(&s); CHECK(s.mode==MODE_AUTO && !pump);
    irrigation_control_update(&s); CHECK(pump);
    irrigation_control_handle_button(&s,BUTTON_MODE); irrigation_control_update(&s);
    CHECK(s.mode==MODE_MANUAL && !pump);
    s.sensor_valid=false;
    irrigation_control_handle_button(&s,BUTTON_PUMP); irrigation_control_update(&s);
    CHECK(s.pump_on && pump && relay_level==GPIO_PIN_SET);
    irrigation_control_handle_button(&s,BUTTON_PUMP); irrigation_control_update(&s);
    CHECK(!s.pump_on && !pump && relay_level==GPIO_PIN_RESET);
    for(unsigned i=0;i<30;i++) irrigation_control_handle_button(&s,BUTTON_UP);
    CHECK(s.setpoint_percent==90);
    for(unsigned i=0;i<30;i++) irrigation_control_handle_button(&s,BUTTON_DOWN);
    CHECK(s.setpoint_percent==10);
    irrigation_control_handle_button(&s,BUTTON_MODE); irrigation_control_update(&s);
    CHECK(s.mode==MODE_ERROR && !pump);
#else
    /* Thu moi mode, moi nut, moi pha do: Control luon ghi PA4 LOW. */
    for(unsigned phase=SOIL_CAL_IDLE;phase<=SOIL_CAL_DONE;phase++)
    for(unsigned mode=MODE_AUTO;mode<=MODE_ERROR;mode++)
    for(unsigned b=0;b<BUTTON_COUNT;b++)
    {
        s.calibration.state=phase; s.mode=mode; s.pump_on=true;
        s.sensor_valid=true; s.soil_percent=0;
        relay_pump_set(true);
        now_ms=100;
        irrigation_control_handle_button(&s,(button_id_t)b);
        irrigation_control_update(&s);
        CHECK(s.mode==MODE_IDLE && !s.pump_on && !pump && relay_level==GPIO_PIN_RESET);
        CHECK(s.setpoint_percent==60);
        if(b==BUTTON_UP) CHECK(s.calibration.state==SOIL_CAL_SETTLING && s.calibration.count==0);
    }
#endif
    return 0;
}

int check_calibration(void)
{
#if !SOIL_SENSOR_CALIBRATED
    soil_calibration_t c;
    char a[18], b[18];
    soil_calibration_init(&c); CHECK(c.state==SOIL_CAL_IDLE && !c.count);
    a[17]='X'; b[17]='Y';
    soil_calibration_format(&c,4095,true,0,a,b);
    CHECK(!strcmp(a,"ADC:4095 N:00/60") && !strcmp(b,"UP:START P:OFF"));
    CHECK(a[17]=='X' && b[17]=='Y');
    soil_calibration_on_sample(&c,1234,true,5000); CHECK(!c.count);
    soil_calibration_start(&c,100);
    soil_calibration_format(&c,1470,true,100,a,b); CHECK(!strcmp(b,"WAIT:20s P:OFF"));
    soil_calibration_on_sample(&c,1,true,99); CHECK(c.state==SOIL_CAL_SETTLING && !c.count);
    soil_calibration_on_sample(&c,1,true,20099); CHECK(c.state==SOIL_CAL_SETTLING && !c.count);
    soil_calibration_update(&c,20100); CHECK(c.state==SOIL_CAL_SAMPLING && !c.count);
    /* Control/LCD 5 Hz khong tu nhan ban mau cu. */
    for(unsigned i=0;i<100;i++)
    {
        soil_calibration_update(&c,20100);
        soil_calibration_format(&c,59,true,20100,a,b);
        CHECK(!c.count && strlen(a)<=16 && strlen(b)<=16);
    }
    soil_calibration_on_sample(&c,59,false,20100); CHECK(!c.count);
    soil_calibration_on_sample(&c,5000,true,20100); CHECK(!c.count);
    for(unsigned i=0;i<60;i++)
    {
        unsigned t=20100+i*1000;
        soil_calibration_on_sample(&c,59-i,true,t);
        CHECK(c.count==i+1);
        if(i<59) CHECK(c.state==SOIL_CAL_SAMPLING);
        soil_calibration_on_sample(&c,4000,true,t);
        soil_calibration_on_sample(&c,4000,true,t+999);
        CHECK(c.count==i+1);
    }
    CHECK(c.state==SOIL_CAL_DONE && c.minimum==0 && c.maximum==59);
    CHECK(c.mean_x10==295 && c.median_x10==295);
    CHECK(c.finished_at_ms==79100);
    const char *expected[]={"MIN:   0 P:OFF","MAX:  59 P:OFF","AVG:  29.5 P:OFF","MED:  29.5 P:OFF"};
    for(unsigned i=0;i<8;i++)
    {
        soil_calibration_format(&c,4095,true,79100+i*2000,a,b);
        CHECK(!strcmp(a,"ADC:4095 N:60/60") && !strcmp(b,expected[i%4]));
        CHECK(strlen(a)<=16 && strlen(b)<=16 && a[17]=='X' && b[17]=='Y');
    }
    /* Restart, ADC loi giua phien: khong dem loi, khong bu mau. */
    soil_calibration_start(&c,80000); CHECK(!c.count && !c.mean_x10);
    soil_calibration_on_sample(&c,1000,true,100000); CHECK(c.count==1);
    soil_calibration_on_sample(&c,2000,false,101000); CHECK(c.count==1);
    soil_calibration_format(&c,2000,false,101000,a,b);
    CHECK(!strcmp(a,"ADC: ERR N:01/60") && !strcmp(b,"ADC ERR P:OFF"));
    soil_calibration_on_sample(&c,1000,true,102000); CHECK(c.count==2);
    soil_calibration_start(&c,102000); CHECK(!c.count && c.state==SOIL_CAL_SETTLING);
    /* Cung ADC nhung la 60 lan doc moi van phai dem; HAL tick tran. */
    soil_calibration_start(&c,0xFFFFFFF0U);
    soil_calibration_on_sample(&c,1000,true,0xFFFFFFEFU); CHECK(!c.count);
    for(unsigned i=0;i<60;i++)
        soil_calibration_on_sample(&c,4095,true,0xFFFFFFF0U+20000+i*1000);
    CHECK(c.state==SOIL_CAL_DONE && c.count==60);
    CHECK(c.minimum==4095 && c.maximum==4095 && c.mean_x10==40950 && c.median_x10==40950);
    soil_calibration_format(&c,4095,true,c.finished_at_ms+4000,a,b);
    CHECK(!strcmp(b,"AVG:4095.0 P:OFF") && strlen(b)==16);
    soil_calibration_format(&c,4095,true,c.finished_at_ms+6000,a,b);
    CHECK(!strcmp(b,"MED:4095.0 P:OFF") && strlen(b)==16);
    /* Outlier: mean co lam tron, median khong bi keo theo. */
    soil_calibration_start(&c,1000);
    for(unsigned i=0;i<60;i++)
        soil_calibration_on_sample(&c,i==59?1:1000,true,21000+i*1000);
    CHECK(c.minimum==1 && c.maximum==1000 && c.mean_x10==9834 && c.median_x10==10000);
#endif
    return 0;
}
'''


def call_arm(elf, symbol, nm):
    syms = subprocess.check_output([nm, str(elf)], text=True)
    address = next(int(line.split()[0], 16) for line in syms.splitlines() if line.endswith(' ' + symbol))
    cpu = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_MCLASS)
    cpu.mem_map(0x10000, 0x10000)
    cpu.mem_map(0x20000000, 0x20000)
    data = elf.read_bytes()
    header = struct.unpack_from('<16sHHIIIIIHHHHHH', data)
    for i in range(header[10]):
        kind, offset, virtual, physical, size, memory, flags, align = struct.unpack_from('<IIIIIIII', data, header[5] + i * header[9])
        if kind == 1 and size:
            cpu.mem_write(virtual, data[offset:offset + size])
    ticks = [0]
    def cycle_counter(uc, access, addr, size, value, context):
        ticks[0] += 1000
        uc.mem_write(addr, struct.pack('<I', ticks[0]))
    cpu.hook_add(UC_HOOK_MEM_READ, cycle_counter, begin=0x2001F004, end=0x2001F007)
    cpu.reg_write(UC_ARM_REG_SP, 0x2001E000)
    cpu.reg_write(UC_ARM_REG_LR, 0x1F001)
    cpu.emu_start(address | 1, 0x1F000, timeout=5000000)
    # A timeout must not be interpreted as a successful return.
    from unicorn.arm_const import UC_ARM_REG_PC
    if cpu.reg_read(UC_ARM_REG_PC) != 0x1F000:
        raise AssertionError(f'{symbol}: did not return')
    result = cpu.reg_read(UC_ARM_REG_R0)
    if result:
        raise AssertionError(f'{symbol}: failed harness assertion at line {result}')


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--gcc', default='arm-none-eabi-gcc')
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    firmware = root / 'firmware/SmartIrrigation'
    nm = args.gcc.replace('gcc', 'nm')
    with tempfile.TemporaryDirectory(prefix='irrigation-checks-') as tmp:
        tmp = Path(tmp)
        (tmp / 'main.h').write_text(MOCK)
        for name in ['adc.h', 'i2c.h', 'gpio.h', 'FreeRTOS.h', 'queue.h']:
            (tmp / name).write_text('#include "main.h"\n')
        (tmp / 'checks.c').write_text(HARNESS)
        (tmp / 'test.ld').write_text('SECTIONS { . = 0x10000; .text : { *(.text*) *(.rodata*) } . = 0x20000000; .data : { *(.data*) } .bss : { *(.bss*) *(COMMON) } end = .; }')
        for calibrated, dry, wet in [(0, 3164, 1576), (1, 3164, 1576), (1, 1576, 3164), (1, 4090, 1470)]:
            elf = tmp / 'checks.elf'
            sources = [firmware / 'Core/Src' / name for name in ['soil_sensor.c', 'soil_calibration.c', 'lcd16x02.c', 'input_events.c', 'irrigation_control.c', 'relay_pump.c', 'gpio.c']]
            subprocess.run([args.gcc, '-mcpu=cortex-m3', '-mthumb', '-Os', '-Wall', '-Werror', '-ffreestanding', '-fno-builtin', '-nostdlib', '--specs=nano.specs', '-I' + str(tmp), '-I' + str(firmware / 'Core/Inc'), f'-DSOIL_SENSOR_CALIBRATED={calibrated}', f'-DSOIL_ADC_DRY={dry}', f'-DSOIL_ADC_WET={wet}', str(tmp / 'checks.c'), *map(str, sources), '-T' + str(tmp / 'test.ld'), '-Wl,--start-group', '-lc', '-lnosys', '-lgcc', '-Wl,--end-group', '-o', str(elf)], check=True)
            checks = ['check_sensor', 'check_lcd', 'check_events', 'check_relay', 'check_control']
            if not calibrated:
                checks.append('check_calibration')
            for symbol in checks:
                call_arm(elf, symbol, nm)
                print(f'PASS {symbol}: calibrated={calibrated}, dry={dry}, wet={wet}')


if __name__ == '__main__':
    main()
