#include "pca9538.h"
#include "board_i2c.h"
#include "stm32f4xx_hal.h"

#define REG_INPUT  0x00u
#define REG_OUTPUT 0x01u
#define REG_POLAR  0x02u
#define REG_CONFIG 0x03u

int pca9538_write_reg(uint8_t addr, uint8_t reg, uint8_t value)
{
	uint8_t buf[2] = {reg, value};
	return HAL_I2C_Master_Transmit(&hi2c1, addr, buf, 2, 100) == HAL_OK ? 0 : -1;
}

int pca9538_read_reg(uint8_t addr, uint8_t reg, uint8_t *value)
{
	if (HAL_I2C_Master_Transmit(&hi2c1, addr, &reg, 1, 100) != HAL_OK) {
		return -1;
	}
	if (HAL_I2C_Master_Receive(&hi2c1, addr, value, 1, 100) != HAL_OK) {
		return -1;
	}
	return 0;
}

void pca9538_oled_reset(void)
{
	uint8_t out = 0xFFu;

	/* bit0 = OLED_RESET, 0 = output */
	pca9538_write_reg(PCA9538_CTRL_ADDR, REG_CONFIG, 0xFEu);
	pca9538_write_reg(PCA9538_CTRL_ADDR, REG_OUTPUT, 0xFFu);
	HAL_Delay(1);

	/* импульс низкого уровня >= 1 мкс */
	out = (uint8_t)(0xFFu & ~0x01u);
	pca9538_write_reg(PCA9538_CTRL_ADDR, REG_OUTPUT, out);
	HAL_Delay(1);
	pca9538_write_reg(PCA9538_CTRL_ADDR, REG_OUTPUT, 0xFFu);
	HAL_Delay(1);
}
