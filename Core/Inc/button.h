#ifndef BUTTON_H
#define BUTTON_H

#include <stdint.h>

#define DEBOUNCE_MS 40u

typedef enum {
	BTN_NONE,
	BTN_PRESS,
	BTN_RELEASE
} btn_event_t;

btn_event_t process_button(void);

#endif /* BUTTON_H */
