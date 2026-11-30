#include "relay_pump.h"

#include "main.h"

static bool pump_on = false;

void relay_pump_init(void)
{
    /* Relay kich muc cao: PA4 LOW = OFF, ca truoc khi scheduler chay. */
    HAL_GPIO_WritePin(RELAY_GPIO_Port, RELAY_Pin, GPIO_PIN_RESET);
    pump_on = false;
}

void relay_pump_set(bool on)
{
    HAL_GPIO_WritePin(RELAY_GPIO_Port, RELAY_Pin,
                      on ? GPIO_PIN_SET : GPIO_PIN_RESET);
    pump_on = on;
}

bool relay_pump_is_on(void)
{
    return pump_on;
}
