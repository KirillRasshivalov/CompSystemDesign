#ifndef RINGBUF_H
#define RINGBUF_H

#include <stdint.h>

#define RINGBUF_SIZE 256u

typedef struct {
	uint8_t data[RINGBUF_SIZE];
	uint16_t head;
	uint16_t tail;
	uint16_t count;
} ringbuf_t;

void rb_init(ringbuf_t *rb);
int rb_push(ringbuf_t *rb, uint8_t b);
int rb_pop(ringbuf_t *rb, uint8_t *b);
void rb_clear(ringbuf_t *rb);

#endif /* RINGBUF_H */
