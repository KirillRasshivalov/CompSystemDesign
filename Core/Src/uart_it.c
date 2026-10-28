#include "uart_it.h"
#include "my_uart.h"


void uart_it_start(void)
{
	my_uart_set_mode(MY_UART_MODE_IT);
}

void uart_it_stop(void)
{
	my_uart_set_mode(MY_UART_MODE_POLL);
}

int uart_it_try_getc(char *c)
{
	return my_uart_try_getc(c);
}

void uart_it_putc(char c)
{
	my_uart_putc(c);
}

void uart_it_write(const char *s, uint16_t n)
{
	my_uart_write(s, n);
}
