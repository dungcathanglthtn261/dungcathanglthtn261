#include "input_events.h"
#include "FreeRTOS.h"
#include "queue.h"
#include "main.h"

static QueueHandle_t events;

void input_events_init(void)
{
    events = xQueueCreate(INPUT_EVENTS_CAPACITY, sizeof(button_id_t));
    if (events == NULL) { Error_Handler(); }
}

bool input_events_post(button_id_t button)
{
    if (events == NULL || (unsigned int)button >= BUTTON_COUNT) { return false; }
    if (__get_IPSR() != 0U)
    {
        BaseType_t wake = pdFALSE;
        BaseType_t result = xQueueSendFromISR(events, &button, &wake);
        portYIELD_FROM_ISR(wake);
        return result == pdPASS;
    }
    return xQueueSend(events, &button, 0U) == pdPASS;
}

bool input_events_take(button_id_t *button)
{
    return events != NULL && button != NULL && xQueueReceive(events, button, 0U) == pdPASS;
}
