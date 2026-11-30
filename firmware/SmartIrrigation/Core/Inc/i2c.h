#ifndef INC_I2C_H_
#define INC_I2C_H_
#include "main.h"
extern I2C_HandleTypeDef hi2c2;
void MX_I2C2_Init(void);
HAL_StatusTypeDef i2c2_reinit(void);
#endif
