#include "ringbuf.h"
#include "stm32f4xx.h"

void rb_init(ringbuf_t *rb)
{
	rb->head = 0;
	rb->tail = 0;
	rb->count = 0;
}

void rb_clear(ringbuf_t *rb)
{
	uint32_t pmask = __get_PRIMASK();
	__disable_irq();
	rb->head = 0;
	rb->tail = 0;
	rb->count = 0;
	__set_PRIMASK(pmask);
}

int rb_push(ringbuf_t *rb, uint8_t b)
{
	int rc = -1;
	uint32_t pmask = __get_PRIMASK();
	__disable_irq();
	if (rb->count < RINGBUF_SIZE) {
		rb->data[rb->head] = b;
		rb->head++;
		if (rb->head >= RINGBUF_SIZE) {
			rb->head = 0;
		}
		rb->count++;
		rc = 0;
	}
	__set_PRIMASK(pmask);
	return rc;
}

int rb_pop(ringbuf_t *rb, uint8_t *b)
{
	int rc = -1;
	uint32_t pmask = __get_PRIMASK();
	__disable_irq();
	if (rb->count > 0u) {
		*b = rb->data[rb->tail];
		rb->tail++;
		if (rb->tail >= RINGBUF_SIZE) {
			rb->tail = 0;
		}
		rb->count--;
		rc = 0;
	}
	__set_PRIMASK(pmask);
	return rc;
}
