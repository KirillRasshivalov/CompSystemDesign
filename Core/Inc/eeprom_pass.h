#ifndef EEPROM_PASS_H
#define EEPROM_PASS_H

#include <stdint.h>

#define PASSWORD_MAX_LEN 8

/* MCP79411 EEPROM I2C address (8-bit, R/W=0) */
#define MCP79411_EEPROM_ADDR 0xAEu

int eeprom_password_load(char *out, uint8_t max_len);
int eeprom_password_save(const char *password);

#endif /* EEPROM_PASS_H */
