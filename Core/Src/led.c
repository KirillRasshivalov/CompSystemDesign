#include "led.h"
#include "main.h"
#include "my_gpio.h"

void turn_on_green(void) {
	my_gpio_write_pin(GPIOD, GPIO_PIN_13, 1);
}

void turn_off_green(void) {
	my_gpio_write_pin(GPIOD, GPIO_PIN_13, 0);
}

void turn_on_red(void) {
	my_gpio_write_pin(GPIOD, GPIO_PIN_15, 1);
}

void turn_off_red(void) {
	my_gpio_write_pin(GPIOD, GPIO_PIN_15, 0);
}

void turn_on_orange(void) {
	my_gpio_write_pin(GPIOD, GPIO_PIN_14, 1);
}

void turn_off_orange(void) {
	my_gpio_write_pin(GPIOD, GPIO_PIN_14, 0);
}

void turn_on_only_green(void) {
	turn_off_orange();
	turn_off_red();
	turn_on_green();
}

void turn_on_only_red(void) {
	turn_off_green();
	turn_off_orange();
	turn_on_red();
}

void turn_on_only_orange(void) {
	turn_off_red();
	turn_off_green();
	turn_on_orange();
}
