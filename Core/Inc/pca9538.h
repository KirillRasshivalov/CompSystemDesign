#ifndef PCA9538_H
#define PCA9538_H

#include <stdint.h>

/* Расширитель с OLED reset и прочими сигналами стенда */
#define PCA9538_CTRL_ADDR  0xE0u

int pca9538_write_reg(uint8_t addr, uint8_t reg, uint8_t value);
int pca9538_read_reg(uint8_t addr, uint8_t reg, uint8_t *value);
void pca9538_oled_reset(void);

#endif /* PCA9538_H */
