#ifndef LOCK_H
#define LOCK_H

#include <stdint.h>

#define MAX_WAIT_TIME 5000u

typedef enum {
	INCORRECT_NUM,
	ALL_ATTEMPTS_END_LIGHT_ON,
	ALL_ATTEMPTS_END_LIGHT_OFF,
	CODE_CORRECT,
	TIMEOUT,
	CORRECT_SINGLE_CODE,
	NONE
} lock_state;


#endif /* LOCK_H */
