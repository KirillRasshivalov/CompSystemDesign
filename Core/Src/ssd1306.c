#include "ssd1306.h"
#include "board_i2c.h"
#include "font6x8.h"
#include "pca9538.h"
#include "stm32f4xx_hal.h"
#include <string.h>

static uint8_t fb[SSD1306_WIDTH * SSD1306_HEIGHT / 8];

static int ssd1306_write(uint8_t control, const uint8_t *data, uint16_t len)
{
	uint8_t buf[17];
	uint16_t i = 0;

	while (i < len) {
		uint16_t chunk = (uint16_t)(len - i);
		uint16_t n;
		if (chunk > 16u) {
			chunk = 16u;
		}
		buf[0] = control;
		for (n = 0; n < chunk; n++) {
			buf[1u + n] = data[i + n];
		}
		if (HAL_I2C_Master_Transmit(&hi2c1, SSD1306_ADDR, buf, (uint16_t)(chunk + 1u), 200) != HAL_OK) {
			return -1;
		}
		i = (uint16_t)(i + chunk);
	}
	return 0;
}

static void ssd1306_cmd_list(const uint8_t *cmds, uint16_t n)
{
	ssd1306_write(0x00, cmds, n);
}

void ssd1306_init(void)
{
	static const uint8_t init_cmds[] = {
		0xAE, 0x20, 0x00, 0xC8, 0x40, 0x81, 0xFF, 0xA1, 0xA6, 0xA8, 0x3F,
		0xA4, 0xD3, 0x00, 0xD5, 0xF0, 0xD9, 0x22, 0xDA, 0x12, 0xDB, 0x20,
		0x8D, 0x14, 0xAF
	};

	pca9538_oled_reset();
	ssd1306_cmd_list(init_cmds, (uint16_t)sizeof(init_cmds));
	ssd1306_clear();
	ssd1306_update();
}

void ssd1306_clear(void)
{
	memset(fb, 0, sizeof(fb));
}

void ssd1306_update(void)
{
	static const uint8_t set_ptr[] = {0x21, 0x00, 0x7F, 0x22, 0x00, 0x07};
	ssd1306_cmd_list(set_ptr, (uint16_t)sizeof(set_ptr));
	ssd1306_write(0x40, fb, (uint16_t)sizeof(fb));
}

void ssd1306_draw_char(uint8_t x, uint8_t y, char c)
{
	uint8_t i;
	uint8_t idx;
	uint8_t page;
	uint8_t bit;

	if (c < 32 || c > 127) {
		c = '?';
	}
	idx = (uint8_t)(c - 32);
	page = (uint8_t)(y / 8u);
	bit = (uint8_t)(y % 8u);

	for (i = 0; i < 6u; i++) {
		uint8_t col = font6x8[idx][i];
		uint16_t pos;
		if ((uint16_t)x + i >= SSD1306_WIDTH || page >= 8u) {
			continue;
		}
		pos = (uint16_t)page * SSD1306_WIDTH + x + i;
		fb[pos] |= (uint8_t)(col << bit);
		if (bit && (page + 1u) < 8u) {
			fb[pos + SSD1306_WIDTH] |= (uint8_t)(col >> (8u - bit));
		}
	}
}

void ssd1306_draw_string(uint8_t x, uint8_t y, const char *s)
{
	while (s && *s) {
		ssd1306_draw_char(x, y, *s++);
		x = (uint8_t)(x + 6u);
		if (x > SSD1306_WIDTH - 6u) {
			break;
		}
	}
}

void ssd1306_show_lock(const char *password_line, const char *status_line, const char *mode_line)
{
	ssd1306_clear();
	ssd1306_draw_string(0, 0, "CODE LOCK Lab3");
	ssd1306_draw_string(0, 16, "Pass:");
	ssd1306_draw_string(36, 16, password_line ? password_line : "");
	ssd1306_draw_string(0, 32, "Stat:");
	ssd1306_draw_string(36, 32, status_line ? status_line : "");
	ssd1306_draw_string(0, 48, mode_line ? mode_line : "");
	ssd1306_update();
}
