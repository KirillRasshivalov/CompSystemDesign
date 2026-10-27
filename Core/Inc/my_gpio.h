#ifndef MYGPIO_H
#define MYGPIO_H

#include <stdint.h>
#include "main.h"

typedef enum {
  MY_GPIO_MODE_INPUT = 0,
  MY_GPIO_MODE_OUTPUT_PP = 1
} my_gpio_mode_t;

typedef enum {
  MY_GPIO_NOPULL = 0,
  MY_GPIO_PULLUP = 1,
  MY_GPIO_PULLDOWN = 2
} my_gpio_pull_t;

void my_gpio_write_pin(GPIO_TypeDef *port, uint16_t pin, uint8_t level);

uint8_t my_gpio_read_pin(GPIO_TypeDef *port, uint16_t pin);

void my_gpio_init_pin(GPIO_TypeDef *port, uint16_t pin, my_gpio_mode_t mode, my_gpio_pull_t pull);

void my_gpio_get_config(GPIO_TypeDef *port, uint16_t pin, my_gpio_mode_t *mode, my_gpio_pull_t *pull);

#endif
