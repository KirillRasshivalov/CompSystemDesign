#include "my_gpio.h"
#include "main.h"

void my_gpio_write_pin(GPIO_TypeDef *port, uint16_t pin, uint8_t level)
{
  if (level)
    port->BSRR = pin;
  else
    port->BSRR = ((uint32_t)pin) << 16;
}

uint8_t my_gpio_read_pin(GPIO_TypeDef *port, uint16_t pin)
{
  return (port->IDR & pin) ? 1u : 0u;
}

void my_gpio_init_pin(GPIO_TypeDef *port, uint16_t pin,
                      my_gpio_mode_t mode, my_gpio_pull_t pull)
{
  uint32_t pin_num = 0;
  while (((pin >> pin_num) & 1u) == 0u) pin_num++;

  port->BSRR = ((uint32_t)pin) << 16;
  port->MODER &= ~(3u << (pin_num * 2));
  if (mode == MY_GPIO_MODE_OUTPUT_PP)
    port->MODER |= (1u << (pin_num * 2));
  port->OTYPER &= ~pin;
  port->OSPEEDR &= ~(3u << (pin_num * 2));
  port->PUPDR &= ~(3u << (pin_num * 2));
  if (pull == MY_GPIO_PULLUP)
    port->PUPDR |= (1u << (pin_num * 2));
  else if (pull == MY_GPIO_PULLDOWN)
    port->PUPDR |= (2u << (pin_num * 2));
}

void my_gpio_get_config(GPIO_TypeDef *port, uint16_t pin,
                        my_gpio_mode_t *mode, my_gpio_pull_t *pull)
{
  uint32_t pin_num = 0;
  while (((pin >> pin_num) & 1u) == 0u) pin_num++;

  uint32_t m = (port->MODER >> (pin_num * 2)) & 3u;
  *mode = (m == 1u) ? MY_GPIO_MODE_OUTPUT_PP : MY_GPIO_MODE_INPUT;

  uint32_t p = (port->PUPDR >> (pin_num * 2)) & 3u;
  if (p == 1u) *pull = MY_GPIO_PULLUP;
  else if (p == 2u) *pull = MY_GPIO_PULLDOWN;
  else *pull = MY_GPIO_NOPULL;
}
