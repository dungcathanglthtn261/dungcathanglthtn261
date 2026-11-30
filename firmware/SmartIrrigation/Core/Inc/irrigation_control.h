/*
 * irrigation_control.h
 *
 *  Created on: Nov 6, 2026
 *      Author: user
 */

#ifndef INC_IRRIGATION_CONTROL_H_
#define INC_IRRIGATION_CONTROL_H_

#include "app_types.h"

void irrigation_control_init(system_data_t *data);

/* Xu ly su kien nut nhan trong task Control.
   Chua hieu chuan: chi UP khoi dong/do lai, cac nut khac khong bat bom. */
void irrigation_control_handle_button(system_data_t *data,
                                      button_id_t button);

/* Cap nhat dieu khien AUTO/MANUAL.
   Chi cho phep AUTO tuoi khi sensor_valid = true.
   SOIL_SENSOR_CALIBRATED=0: luon OFF, khong phu thuoc mode/sensor_valid. */
void irrigation_control_update(system_data_t *data);

#endif /* INC_IRRIGATION_CONTROL_H_ */
