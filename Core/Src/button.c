#include "button.h"
#include "main.h"
#include "my_gpio.h"

static GPIO_PinState raw_prev;
static GPIO_PinState stable;
static uint32_t t_change;
static uint8_t inited = 0;

btn_event_t process_button(void) {
	GPIO_PinState raw = my_gpio_read_pin(GPIOC, GPIO_PIN_15);
	uint32_t now = HAL_GetTick();
	btn_event_t ev = BTN_NONE;
	if (!inited) {
	  raw_prev = raw;
	  stable = raw;
	  t_change = now;
	  inited = 1;
	  return BTN_NONE;
	}
	if (raw != raw_prev) {
	  raw_prev = raw;
	  t_change = now;
	} else if ((now - t_change) >= DEBOUNCE_MS && raw != stable) {
	  GPIO_PinState old = stable;
	  stable = raw;
	  if (stable == GPIO_PIN_RESET && old == GPIO_PIN_SET) {
	    ev = BTN_PRESS;
	  }
	  else if (stable == GPIO_PIN_SET && old == GPIO_PIN_RESET) {
	    ev = BTN_RELEASE;
	  }
	}
	return ev;
}
