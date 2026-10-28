#ifndef UART_IT_H
#define UART_IT_H

#include <stdint.h>

void uart_it_start(void);
void uart_it_stop(void);
int uart_it_try_getc(char *c);
void uart_it_putc(char c);
void uart_it_write(const char *s, uint16_t n);

#endif /* UART_IT_H */
