#ifndef INC_INPUT_EVENTS_H_
#define INC_INPUT_EVENTS_H_
#include "app_types.h"
#define INPUT_EVENTS_CAPACITY 32U
void input_events_init(void);
bool input_events_post(button_id_t button);
bool input_events_take(button_id_t *button);
#endif
