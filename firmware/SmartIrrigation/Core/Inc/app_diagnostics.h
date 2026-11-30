#ifndef INC_APP_DIAGNOSTICS_H_
#define INC_APP_DIAGNOSTICS_H_

#include <stdint.h>

typedef enum
{
    APP_BOOT_HAL = 1, APP_BOOT_CLOCK, APP_BOOT_GPIO, APP_BOOT_ADC,
    APP_BOOT_UART, APP_BOOT_I2C, APP_BOOT_RTOS, APP_BOOT_SCHEDULER,
    APP_BOOT_DISPLAY
} app_boot_stage_t;

/* Xem trong Expressions/Live Expressions. Khong truyen I/O tu fault handler. */
typedef struct
{
    uint32_t boot_stage;
    uint32_t error_handler;
    uintptr_t error_return_address;
    uint32_t fault_exception;
    uint32_t cfsr, hfsr, bfar, mmfar;
    const char *assert_file;
    uint32_t assert_line;
    const char *stack_overflow_task;
    uint32_t tasks_created; /* bit 0..4: button, sensor, control, display, UART */
    uint32_t tasks_started;
    uint32_t rtos_heap_free_after_init;
    uint32_t display_loops;
    uint32_t display_last_tick;
    uint32_t display_frames_sent; /* HAL TX thanh cong, khong xac nhan chu tren LCD */
    uint32_t display_stack_free_words;
} app_diagnostics_t;

extern volatile app_diagnostics_t g_app_diag;
void app_rtos_assert(const char *file, uint32_t line);

#endif
