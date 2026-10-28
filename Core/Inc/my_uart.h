#ifndef MY_UART_H
#define MY_UART_H

#include <stdint.h>

typedef enum {
	MY_UART_MODE_POLL = 0,
	MY_UART_MODE_IT = 1
} my_uart_mode_t;

/* Инициализация USART6 + пинов PC6/PC7 (без HAL_UART_*) */
void my_uart_init(uint32_t baud);

/* Режим опроса или прерываний */
void my_uart_set_mode(my_uart_mode_t mode);
my_uart_mode_t my_uart_get_mode(void);

/* Неблокирующий приём: 1 — байт есть, 0 — нет */
int my_uart_try_getc(char *c);

/* Передача */
void my_uart_putc(char c);
void my_uart_write(const char *s, uint16_t n);

/* Проверка состояния */
int my_uart_rx_ready(void);
int my_uart_tx_ready(void);

/* Вызывать из USART6_IRQHandler */
void my_uart_irq_handler(void);

#endif /* MY_UART_H */
