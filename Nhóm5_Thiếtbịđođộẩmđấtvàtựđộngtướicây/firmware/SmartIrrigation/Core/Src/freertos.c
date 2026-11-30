/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "app_types.h"
#include "app_config.h"
#include "soil_sensor.h"
#include "button.h"
#include "relay_pump.h"
#include "lcd16x02.h"
#include "uart_comm.h"
#include "irrigation_control.h"
#include "input_events.h"
#include "app_diagnostics.h"
#include <stdio.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
system_data_t g_system_data =
{
    .soil_percent = 0U,
    .setpoint_percent = DEFAULT_SETPOINT,
    .mode = MODE_AUTO,
    .pump_on = false,
    .sensor_valid = false
};
/* USER CODE END Variables */
osThreadId buttonTaskHandle;
osThreadId sensorTaskHandle;
osThreadId controlTaskHandle;
osThreadId displayTaskHandle;
osThreadId uartTaskHandle;
osMutexId systemDataMutexHandle;

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void StartbuttonTask(void const * argument);
void StartsensorTask(void const * argument);
void StartcontrolTask(void const * argument);
void StartdisplayTask(void const * argument);
void StartuartTask(void const * argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/* GetIdleTaskMemory prototype (linked to static allocation support) */
void vApplicationGetIdleTaskMemory( StaticTask_t **ppxIdleTaskTCBBuffer, StackType_t **ppxIdleTaskStackBuffer, uint32_t *pulIdleTaskStackSize );

/* USER CODE BEGIN GET_IDLE_TASK_MEMORY */
static StaticTask_t xIdleTaskTCBBuffer;
static StackType_t xIdleStack[configMINIMAL_STACK_SIZE];

void vApplicationGetIdleTaskMemory( StaticTask_t **ppxIdleTaskTCBBuffer, StackType_t **ppxIdleTaskStackBuffer, uint32_t *pulIdleTaskStackSize )
{
  *ppxIdleTaskTCBBuffer = &xIdleTaskTCBBuffer;
  *ppxIdleTaskStackBuffer = &xIdleStack[0];
  *pulIdleTaskStackSize = configMINIMAL_STACK_SIZE;
  /* place for user code */
}
/* USER CODE END GET_IDLE_TASK_MEMORY */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */
  input_events_init();
  /* USER CODE END Init */
  /* Create the mutex(es) */
  /* definition and creation of systemDataMutex */
  osMutexDef(systemDataMutex);
  systemDataMutexHandle = osMutexCreate(osMutex(systemDataMutex));

  /* USER CODE BEGIN RTOS_MUTEX */
  if (systemDataMutexHandle == NULL) { Error_Handler(); }
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* definition and creation of buttonTask */
  osThreadDef(buttonTask, StartbuttonTask, osPriorityNormal, 0, 128);
  buttonTaskHandle = osThreadCreate(osThread(buttonTask), NULL);

  /* definition and creation of sensorTask */
  osThreadDef(sensorTask, StartsensorTask, osPriorityNormal, 0, 128);
  sensorTaskHandle = osThreadCreate(osThread(sensorTask), NULL);

  /* definition and creation of controlTask */
  osThreadDef(controlTask, StartcontrolTask, osPriorityAboveNormal, 0, 128);
  controlTaskHandle = osThreadCreate(osThread(controlTask), NULL);

  /* definition and creation of displayTask */
  osThreadDef(displayTask, StartdisplayTask, osPriorityBelowNormal, 0, 384);
  displayTaskHandle = osThreadCreate(osThread(displayTask), NULL);

  /* definition and creation of uartTask */
  osThreadDef(uartTask, StartuartTask, osPriorityBelowNormal, 0, 384);
  uartTaskHandle = osThreadCreate(osThread(uartTask), NULL);

  /* USER CODE BEGIN RTOS_THREADS */
  g_app_diag.tasks_created = (buttonTaskHandle != NULL ? 1U : 0U) |
                            (sensorTaskHandle != NULL ? 2U : 0U) |
                            (controlTaskHandle != NULL ? 4U : 0U) |
                            (displayTaskHandle != NULL ? 8U : 0U) |
                            (uartTaskHandle != NULL ? 16U : 0U);
  g_app_diag.rtos_heap_free_after_init = xPortGetFreeHeapSize();
  if (g_app_diag.tasks_created != 0x1FU) { Error_Handler(); }
  /* USER CODE END RTOS_THREADS */

}

/* USER CODE BEGIN Header_StartbuttonTask */
/**
  * @brief  Function implementing the buttonTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartbuttonTask */
void StartbuttonTask(void const * argument)
{
  /* USER CODE BEGIN StartbuttonTask */
  taskENTER_CRITICAL();
  g_app_diag.tasks_started |= 1U;
  taskEXIT_CRITICAL();
	button_init();
  /* Infinite loop */
  for(;;)
  {
    button_process();

    for (uint32_t i = 0U; i < BUTTON_COUNT; i++)
    {
      if (button_take_press((button_id_t)i))
      {
        (void)input_events_post((button_id_t)i);
      }
    }

    osDelay(BUTTON_PERIOD_MS);
  }
  /* USER CODE END StartbuttonTask */
}

/* USER CODE BEGIN Header_StartsensorTask */
/**
* @brief Function implementing the sensorTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartsensorTask */
void StartsensorTask(void const * argument)
{
  /* USER CODE BEGIN StartsensorTask */
  taskENTER_CRITICAL();
  g_app_diag.tasks_started |= 2U;
  taskEXIT_CRITICAL();
  soil_sensor_init();
  TickType_t last_sensor_wake = xTaskGetTickCount();
  /* Infinite loop */
  for(;;)
  {
    uint8_t percent = 0U;
    uint16_t raw = 0U;
#if !SOIL_SENSOR_CALIBRATED
    uint32_t sampled_at_ms = HAL_GetTick();
#endif
    bool adc_ok = soil_sensor_read_raw(&raw);
    bool ok = adc_ok && soil_sensor_convert_percent(raw, &percent);

    if (osMutexWait(systemDataMutexHandle, osWaitForever) == osOK)
    {
      if (ok) { g_system_data.soil_percent = percent; }
      g_system_data.sensor_valid = ok;
      g_system_data.soil_raw = raw;
      g_system_data.adc_valid = adc_ok;
#if !SOIL_SENSOR_CALIBRATED
      soil_calibration_on_sample(&g_system_data.calibration, raw, adc_ok, sampled_at_ms);
#endif
      osMutexRelease(systemDataMutexHandle);
    }

    /* Nhip 1 Hz khong cong don thoi gian chuyen doi ADC. Nhuong CPU khi cho. */
    vTaskDelayUntil(&last_sensor_wake, pdMS_TO_TICKS(SENSOR_PERIOD_MS));
  }
  /* USER CODE END StartsensorTask */
}

/* USER CODE BEGIN Header_StartcontrolTask */
/**
* @brief Function implementing the controlTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartcontrolTask */
void StartcontrolTask(void const * argument)
{
  /* USER CODE BEGIN StartcontrolTask */
  taskENTER_CRITICAL();
  g_app_diag.tasks_started |= 4U;
  taskEXIT_CRITICAL();

  if (osMutexWait(systemDataMutexHandle, osWaitForever) == osOK)
  {
    irrigation_control_init(&g_system_data);
    osMutexRelease(systemDataMutexHandle);
  }
  /* Infinite loop */
  for(;;)
  {
    if (osMutexWait(systemDataMutexHandle, osWaitForever) == osOK)
    {
      /* FIFO giu thu tu nut/UART; gioi han cong viec moi chu ky 100 ms. */
      button_id_t event;
      for (uint32_t i = 0U; i < INPUT_EVENTS_CAPACITY && input_events_take(&event); i++)
      {
        irrigation_control_handle_button(&g_system_data, event);
      }
      irrigation_control_update(&g_system_data);
      osMutexRelease(systemDataMutexHandle);
    }

    osDelay(CONTROL_PERIOD_MS);
  }
  /* USER CODE END StartcontrolTask */
}

/* USER CODE BEGIN Header_StartdisplayTask */
/**
* @brief Function implementing the displayTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartdisplayTask */
void StartdisplayTask(void const * argument)
{
  /* USER CODE BEGIN StartdisplayTask */
#if SOIL_SENSOR_CALIBRATED
  static const char *const MODE_STR[] = { "AUTO", "MAN", "IDLE", "ERR" };   /* theo thu tu system_mode_t */
#endif
  char line1[17];
  char line2[17];
  uint32_t last_lcd_attempt = HAL_GetTick();

  taskENTER_CRITICAL();
  g_app_diag.tasks_started |= 8U;
  taskEXIT_CRITICAL();
  g_app_diag.boot_stage = APP_BOOT_DISPLAY;
  g_app_diag.display_last_tick = HAL_GetTick();
  lcd16x02_init();
  lcd16x02_write_line(0U, "Smart Irrigation");
  osDelay(800);
  /* Infinite loop */
  for(;;)
  {
    g_app_diag.display_loops++;
    g_app_diag.display_last_tick = HAL_GetTick();
    g_app_diag.display_stack_free_words = uxTaskGetStackHighWaterMark(NULL);
    if (!lcd16x02_is_ready() && (uint32_t)(HAL_GetTick() - last_lcd_attempt) >= 2000U)
    {
      lcd16x02_init();
      last_lcd_attempt = HAL_GetTick();
    }
    if (osMutexWait(systemDataMutexHandle, osWaitForever) == osOK)
    {
      g_system_data.lcd_address = lcd16x02_address();
      system_data_t s = g_system_data;
      osMutexRelease(systemDataMutexHandle);           /* ghi LCD cham, khong giu mutex */

#if !SOIL_SENSOR_CALIBRATED
      soil_calibration_format(&s.calibration, s.soil_raw, s.adc_valid,
                              HAL_GetTick(), line1, line2);
#else
      if (s.sensor_valid)
      {
        snprintf(line1, sizeof line1, "SOIL%3u%% SET%3u%%", s.soil_percent, s.setpoint_percent);
      }
      else
      {
        snprintf(line1, sizeof line1, "SOIL ERR SET%3u%%", s.setpoint_percent);
      }
      snprintf(line2, sizeof line2, "%-4s  PUMP:%-3s",
               MODE_STR[s.mode], s.pump_on ? "ON" : "OFF");
#endif
      lcd16x02_write_line(0U, line1);
      lcd16x02_write_line(1U, line2);
      if (lcd16x02_is_ready()) { g_app_diag.display_frames_sent++; }
    }

    osDelay(DISPLAY_PERIOD_MS);
  }
  /* USER CODE END StartdisplayTask */
}

/* USER CODE BEGIN Header_StartuartTask */
/**
* @brief Function implementing the uartTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartuartTask */
void StartuartTask(void const * argument)
{
  /* USER CODE BEGIN StartuartTask */
  taskENTER_CRITICAL();
  g_app_diag.tasks_started |= 16U;
  taskEXIT_CRITICAL();
  /* Infinite loop */
	system_data_t snapshot;

	uart_comm_init();

  for (;;)
  {
	if (osMutexWait(systemDataMutexHandle, osWaitForever) == osOK)
	{
	  snapshot = g_system_data;
	  osMutexRelease(systemDataMutexHandle);

	  uart_comm_send_status(&snapshot);
	}

	osDelay(UART_PERIOD_MS);
  }
  /* USER CODE END StartuartTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */
void app_rtos_assert(const char *file, uint32_t line)
{
  g_app_diag.assert_file = file;
  g_app_diag.assert_line = line;
  Error_Handler();
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *name)
{
  (void)task;
  g_app_diag.stack_overflow_task = name;
  Error_Handler();
}

/* USER CODE END Application */

