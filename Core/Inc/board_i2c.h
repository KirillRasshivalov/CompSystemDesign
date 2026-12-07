#ifndef BOARD_I2C_H
#define BOARD_I2C_H

#include "stm32f4xx_hal.h"

extern I2C_HandleTypeDef hi2c1;

void board_i2c_init(void);

#endif /* BOARD_I2C_H */
