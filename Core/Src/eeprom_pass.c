#include "eeprom_pass.h"
#include "board_i2c.h"
#include "stm32f4xx_hal.h"
#include <string.h>
#include <ctype.h>

#define MAGIC0 0x4Cu /* 'L' */
#define MAGIC1 0x4Bu /* 'K' */
#define EE_BASE 0x00u

static int ee_write_byte(uint8_t mem_addr, uint8_t value)
{
	uint8_t buf[2] = {mem_addr, value};
	if (HAL_I2C_Master_Transmit(&hi2c1, MCP79411_EEPROM_ADDR, buf, 2, 100) != HAL_OK) {
		return -1;
	}
	HAL_Delay(6); /* цикл записи EEPROM */
	return 0;
}

static int ee_read_bytes(uint8_t mem_addr, uint8_t *dst, uint16_t len)
{
	if (HAL_I2C_Master_Transmit(&hi2c1, MCP79411_EEPROM_ADDR, &mem_addr, 1, 100) != HAL_OK) {
		return -1;
	}
	if (HAL_I2C_Master_Receive(&hi2c1, MCP79411_EEPROM_ADDR, dst, len, 100) != HAL_OK) {
		return -1;
	}
	return 0;
}

int eeprom_password_load(char *out, uint8_t max_len)
{
	uint8_t raw[2 + 1 + PASSWORD_MAX_LEN];
	uint8_t len;
	uint8_t i;

	if (!out || max_len == 0) {
		return -1;
	}

	memset(out, '*', max_len);
	if (max_len > PASSWORD_MAX_LEN) {
		max_len = PASSWORD_MAX_LEN;
	}

	if (ee_read_bytes(EE_BASE, raw, (uint16_t)sizeof(raw)) != 0) {
		return -1;
	}
	if (raw[0] != MAGIC0 || raw[1] != MAGIC1) {
		return -1;
	}

	len = raw[2];
	if (len == 0 || len > PASSWORD_MAX_LEN) {
		return -1;
	}

	for (i = 0; i < PASSWORD_MAX_LEN; i++) {
		out[i] = '*';
	}
	for (i = 0; i < len && i < max_len; i++) {
		char c = (char)tolower((unsigned char)raw[3u + i]);
		if (!isalnum((unsigned char)c)) {
			return -1;
		}
		out[i] = c;
	}
	return (int)len;
}

int eeprom_password_save(const char *password)
{
	uint8_t i;
	uint8_t len = 0;

	if (!password) {
		return -1;
	}

	/* пароль в RAM: до 8 символов, хвост заполнен '*' (без '\0') */
	while (len < PASSWORD_MAX_LEN) {
		char ch = password[len];
		if (ch == '*' || ch == '\0') {
			break;
		}
		if (!isalnum((unsigned char)ch)) {
			return -1;
		}
		len++;
	}
	if (len == 0) {
		return -1;
	}

	if (ee_write_byte((uint8_t)(EE_BASE + 0u), MAGIC0) != 0) return -1;
	if (ee_write_byte((uint8_t)(EE_BASE + 1u), MAGIC1) != 0) return -1;
	if (ee_write_byte((uint8_t)(EE_BASE + 2u), len) != 0) return -1;

	for (i = 0; i < PASSWORD_MAX_LEN; i++) {
		uint8_t b = (i < len) ? (uint8_t)tolower((unsigned char)password[i]) : (uint8_t)'*';
		if (ee_write_byte((uint8_t)(EE_BASE + 3u + i), b) != 0) {
			return -1;
		}
	}
	return 0;
}
