#include "my_uart.h"
#include "ringbuf.h"
#include "stm32f427xx.h"

/*
 * Собственный драйвер USART6 на регистрах (USART_TypeDef).
 * Без HAL_UART_* / LL_USART_*.
 * PCLK для USART6 при текущем тактировании проекта: HSI 16 МГц, APB2 div=1.
 */

#define MY_UART            USART6
#define MY_UART_IRQn       USART6_IRQn
#define MY_UART_PCLK_HZ    16000000u

static ringbuf_t rx_q;
static ringbuf_t tx_q;
static volatile my_uart_mode_t mode = MY_UART_MODE_POLL;

static void my_uart_gpio_clock_init(void)
{
	/* GPIOC clock */
	RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;
	/* USART6 clock (APB2) */
	RCC->APB2ENR |= RCC_APB2ENR_USART6EN;
	(void)RCC->APB2ENR; /* небольшая задержка после включения тактирования */
}

static void my_uart_gpio_af_init(void)
{
	/* PC6 = TX, PC7 = RX → AF8 (USART6) */
	/* MODER: 10 = alternate */
	GPIOC->MODER &= ~((3u << (6u * 2u)) | (3u << (7u * 2u)));
	GPIOC->MODER |=  ((2u << (6u * 2u)) | (2u << (7u * 2u)));

	/* OTYPER: push-pull */
	GPIOC->OTYPER &= ~((1u << 6u) | (1u << 7u));

	/* OSPEEDR: high */
	GPIOC->OSPEEDR |= ((3u << (6u * 2u)) | (3u << (7u * 2u)));

	/* PUPDR: none */
	GPIOC->PUPDR &= ~((3u << (6u * 2u)) | (3u << (7u * 2u)));

	/* AFR[0] для пинов 0..7: AF8 = 8 */
	GPIOC->AFR[0] &= ~((0xFu << (6u * 4u)) | (0xFu << (7u * 4u)));
	GPIOC->AFR[0] |=  ((8u << (6u * 4u)) | (8u << (7u * 4u)));
}

static uint16_t my_uart_calc_brr(uint32_t pclk, uint32_t baud)
{
	/* OVER8=0: BRR = (pclk + baud/2) / baud  (как в HAL для F4 sampling16) */
	return (uint16_t)((pclk + (baud / 2u)) / baud);
}

static void my_uart_hw_enable(uint32_t baud)
{
	MY_UART->CR1 &= ~USART_CR1_UE;

	MY_UART->CR1 = 0;
	MY_UART->CR2 = 0;
	MY_UART->CR3 = 0;

	MY_UART->BRR = my_uart_calc_brr(MY_UART_PCLK_HZ, baud);

	/* 8N1, TX+RX */
	MY_UART->CR1 = USART_CR1_TE | USART_CR1_RE;
	MY_UART->CR1 |= USART_CR1_UE;
}

static void my_uart_irq_disable_lines(void)
{
	MY_UART->CR1 &= ~(USART_CR1_RXNEIE | USART_CR1_TXEIE);
	NVIC_DisableIRQ(MY_UART_IRQn);
}

static void my_uart_kick_tx_it(void)
{
	if (MY_UART->CR1 & USART_CR1_TXEIE) {
		return; /* уже шлём по TXE */
	}
	if (tx_q.count > 0u) {
		MY_UART->CR1 |= USART_CR1_TXEIE;
	}
}

static void my_uart_putc_blocking(char c)
{
	while ((MY_UART->SR & USART_SR_TXE) == 0u) {
		/* ждём освобождения DR */
	}
	MY_UART->DR = (uint16_t)((uint8_t)c);
}

void my_uart_init(uint32_t baud)
{
	rb_init(&rx_q);
	rb_init(&tx_q);
	mode = MY_UART_MODE_POLL;

	my_uart_gpio_clock_init();
	my_uart_gpio_af_init();
	my_uart_hw_enable(baud);

	my_uart_irq_disable_lines();
	NVIC_SetPriority(MY_UART_IRQn, 5);
}

void my_uart_set_mode(my_uart_mode_t new_mode)
{
	my_uart_irq_disable_lines();
	rb_clear(&rx_q);
	rb_clear(&tx_q);

	/* сброс ошибок: читать SR затем DR */
	(void)MY_UART->SR;
	(void)MY_UART->DR;

	mode = new_mode;

	if (new_mode == MY_UART_MODE_IT) {
		NVIC_EnableIRQ(MY_UART_IRQn);
		MY_UART->CR1 |= USART_CR1_RXNEIE;
	} else {
		NVIC_DisableIRQ(MY_UART_IRQn);
		MY_UART->CR1 &= ~(USART_CR1_RXNEIE | USART_CR1_TXEIE);
	}
}

my_uart_mode_t my_uart_get_mode(void)
{
	return mode;
}

int my_uart_rx_ready(void)
{
	if (mode == MY_UART_MODE_IT) {
		return (rx_q.count > 0u) ? 1 : 0;
	}
	return ((MY_UART->SR & USART_SR_RXNE) != 0u) ? 1 : 0;
}

int my_uart_tx_ready(void)
{
	if (mode == MY_UART_MODE_IT) {
		return (tx_q.count < RINGBUF_SIZE) ? 1 : 0;
	}
	return ((MY_UART->SR & USART_SR_TXE) != 0u) ? 1 : 0;
}

int my_uart_try_getc(char *c)
{
	if (mode == MY_UART_MODE_IT) {
		uint8_t b;
		if (rb_pop(&rx_q, &b) != 0) {
			return 0;
		}
		*c = (char)b;
		return 1;
	}

	if ((MY_UART->SR & USART_SR_RXNE) == 0u) {
		return 0;
	}
	*c = (char)(MY_UART->DR & 0xFFu);
	return 1;
}

void my_uart_putc(char c)
{
	if (mode == MY_UART_MODE_IT) {
		/* Не теряем байты, если TX-буфер временно полон */
		while (rb_push(&tx_q, (uint8_t)c) != 0) {
			my_uart_kick_tx_it();
		}
		my_uart_kick_tx_it();
		return;
	}
	my_uart_putc_blocking(c);
}

void my_uart_write(const char *s, uint16_t n)
{
	uint16_t i;
	for (i = 0; i < n; i++) {
		my_uart_putc(s[i]);
	}
}

void my_uart_irq_handler(void)
{
	uint32_t sr = MY_UART->SR;

	/* Приём */
	if ((sr & USART_SR_RXNE) && (MY_UART->CR1 & USART_CR1_RXNEIE)) {
		uint8_t b = (uint8_t)(MY_UART->DR & 0xFFu);
		(void)rb_push(&rx_q, b);
	}

	/* Передача */
	if ((sr & USART_SR_TXE) && (MY_UART->CR1 & USART_CR1_TXEIE)) {
		uint8_t b;
		if (rb_pop(&tx_q, &b) == 0) {
			MY_UART->DR = b;
		} else {
			MY_UART->CR1 &= ~USART_CR1_TXEIE;
		}
	}

	/* Сброс overrun: SR + DR */
	if (sr & USART_SR_ORE) {
		(void)MY_UART->DR;
	}
}
