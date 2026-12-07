/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Lab 3 variant 5 — code lock + OLED + EEPROM
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <ctype.h>
#include <string.h>
#include <stdio.h>
#include "button.h"
#include "led.h"
#include "lock.h"
#include "my_gpio.h"
#include "my_uart.h"
#include "board_i2c.h"
#include "ssd1306.h"
#include "eeprom_pass.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define CMD_BUF_SIZE 64
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
static char password[PASSWORD_MAX_LEN];
static char new_password[PASSWORD_MAX_LEN];
static char typed_line[PASSWORD_MAX_LEN + 1];
static char status_line[24];
static uint8_t index_of_input;
static uint8_t index_pos;
static uint8_t prev_index;
static uint32_t attempts;
static lock_state curr_lock_state;
static programm_mode curr_programm_mode;
static uint32_t start_time_wait;
static uint32_t start_time_attempts_end;
static uint32_t start_time_await;
static uint8_t display_dirty;
static char cmd_buf[CMD_BUF_SIZE];
static uint8_t cmd_len;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
/* USER CODE BEGIN PFP */
static void reply(const char *s);
static void password_reset_default(void);
static void refresh_display(void);
static void set_status(const char *s);
static void typed_clear(void);
static void typed_append(char c);
static void process_lock_char(char c);
static void handle_command(char *line);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

static void reply(const char *s)
{
	my_uart_write(s, (uint16_t)strlen(s));
}

static void password_reset_default(void)
{
	uint8_t i;
	for (i = 0; i < PASSWORD_MAX_LEN; i++) {
		password[i] = (char)('a' + i);
		new_password[i] = '*';
	}
}

static void refresh_display(void)
{
	char mode_line[24];
	if (curr_programm_mode == INTERRAPTING_MODE) {
		snprintf(mode_line, sizeof(mode_line), "UART: IT");
	} else {
		snprintf(mode_line, sizeof(mode_line), "UART: POLL");
	}
	ssd1306_show_lock(typed_line, status_line, mode_line);
	display_dirty = 0;
}

static void set_status(const char *s)
{
	strncpy(status_line, s, sizeof(status_line) - 1u);
	status_line[sizeof(status_line) - 1u] = '\0';
	display_dirty = 1;
}

static void typed_clear(void)
{
	typed_line[0] = '\0';
	display_dirty = 1;
}

static void typed_append(char c)
{
	size_t n = strlen(typed_line);
	if (n < PASSWORD_MAX_LEN) {
		typed_line[n] = c;
		typed_line[n + 1u] = '\0';
		display_dirty = 1;
	}
}

static void process_lock_char(char c)
{
	uint8_t got_char = 1;

	switch (c) {
	case '+':
		curr_lock_state = START_ENTER_NEW_COMBINATION;
		index_of_input = 0;
		for (int i = 0; i < PASSWORD_MAX_LEN; i++) {
			new_password[i] = '*';
		}
		typed_clear();
		set_status("NEW PASS");
		reply("OK NEWPASS\n");
		return;
	case '\r':
	case '\n':
		if (curr_lock_state == START_ENTER_NEW_COMBINATION && index_of_input > 0) {
			curr_lock_state = CONFIRM_NEW_COMBINATION;
			set_status("CONFIRM y?");
			reply("OK CONFIRM\n");
		}
		return;
	case 'y':
	case 'Y':
		if (curr_lock_state == CONFIRM_NEW_COMBINATION) {
			for (int i = 0; i < PASSWORD_MAX_LEN; i++) {
				password[i] = new_password[i];
				new_password[i] = '*';
			}
			eeprom_password_save(password);
			index_pos = 0;
			index_of_input = 0;
			typed_clear();
			curr_lock_state = START_ENTER_COMBINATION;
			set_status("SAVED");
			reply("OK SAVED\n");
			return;
		}
		break;
	default:
		break;
	}

	switch (curr_lock_state) {
	case START_ENTER_COMBINATION:
		if (got_char) {
			typed_append((char)tolower((unsigned char)c));
			if (password[index_pos] == (char)tolower((unsigned char)c)) {
				start_time_wait = HAL_GetTick();
				turn_on_only_orange();
				curr_lock_state = CORRECT_SINGLE_CODE;
				index_pos++;
				prev_index = index_pos;
				start_time_await = HAL_GetTick();
				set_status("DIGIT OK");
			} else {
				/* Один неверный символ = одна попытка пароля целиком.
				 * Дальше ~3.5 с игнор KEY, чтобы Unlock не накрутил счётчик. */
				index_pos = 0;
				attempts++;
				typed_clear();
				start_time_wait = HAL_GetTick();
				turn_on_only_red();
				if (attempts >= 3) {
					start_time_attempts_end = HAL_GetTick();
					attempts = 0;
					curr_lock_state = ALL_ATTEMPTS_END_LIGHT_ON;
					set_status("DENIED");
					reply("STATUS DENIED\n");
				} else {
					curr_lock_state = INCORRECT_NUM;
					set_status("WRONG PASS");
					reply("STATUS WRONG PASS\n");
				}
			}
			if (index_pos == PASSWORD_MAX_LEN ||
			    (index_pos < PASSWORD_MAX_LEN && password[index_pos] == '*')) {
				start_time_wait = HAL_GetTick();
				turn_on_only_green();
				attempts = 0;
				index_pos = 0;
				curr_lock_state = CODE_CORRECT;
				set_status("ACCESS");
				reply("STATUS ACCESS\n");
			} else if (curr_lock_state == CORRECT_SINGLE_CODE) {
				reply("OK\n");
			}
		}
		break;

	case START_ENTER_NEW_COMBINATION:
		if (got_char) {
			if (!isalnum((unsigned char)c)) {
				curr_lock_state = START_ENTER_COMBINATION;
				index_of_input = 0;
				set_status("BAD CHAR");
				reply("ERR CHAR\n");
			} else {
				char small = (char)tolower((unsigned char)c);
				new_password[index_of_input] = small;
				index_of_input++;
				typed_append(small);
				if (index_of_input == PASSWORD_MAX_LEN) {
					curr_lock_state = CONFIRM_NEW_COMBINATION;
					set_status("CONFIRM y?");
					reply("OK CONFIRM\n");
				} else {
					reply("OK\n");
				}
			}
		}
		break;

	case CONFIRM_NEW_COMBINATION:
		index_of_input = 0;
		for (int i = 0; i < PASSWORD_MAX_LEN; i++) {
			new_password[i] = '*';
		}
		curr_lock_state = START_ENTER_COMBINATION;
		typed_clear();
		set_status("CANCEL");
		reply("ERR CANCEL\n");
		break;

	default:
		reply("ERR BUSY\n");
		break;
	}
}

static void handle_command(char *line)
{
	while (*line == ' ' || *line == '\t') {
		line++;
	}
	if (*line == '\0') {
		return;
	}

	if (strncmp(line, "PING", 4) == 0) {
		reply("PONG\n");
		return;
	}

	if (strncmp(line, "IN ", 3) == 0) {
		strncpy(typed_line, line + 3, PASSWORD_MAX_LEN);
		typed_line[PASSWORD_MAX_LEN] = '\0';
		display_dirty = 1;
		set_status("TYPING");
		reply("OK\n");
		return;
	}

	if (strncmp(line, "KEY ", 4) == 0) {
		char c = line[4];
		if (c == '\0') {
			reply("ERR\n");
			return;
		}
		process_lock_char(c);
		return;
	}

	if (strncmp(line, "CLR", 3) == 0) {
		typed_clear();
		index_pos = 0;
		index_of_input = 0;
		curr_lock_state = START_ENTER_COMBINATION;
		set_status("WAIT");
		reply("OK\n");
		return;
	}

	if (strncmp(line, "SET ", 4) == 0) {
		char tmp[PASSWORD_MAX_LEN + 1];
		size_t n = 0;
		const char *p = line + 4;
		memset(tmp, 0, sizeof(tmp));
		while (*p && n < PASSWORD_MAX_LEN) {
			if (!isalnum((unsigned char)*p)) {
				reply("ERR\n");
				return;
			}
			tmp[n++] = (char)tolower((unsigned char)*p++);
		}
		if (n == 0) {
			reply("ERR\n");
			return;
		}
		for (uint8_t i = 0; i < PASSWORD_MAX_LEN; i++) {
			password[i] = (i < n) ? tmp[i] : '*';
		}
		if (eeprom_password_save(password) != 0) {
			reply("ERR EEPROM\n");
			set_status("EE FAIL");
			return;
		}
		typed_clear();
		index_pos = 0;
		curr_lock_state = START_ENTER_COMBINATION;
		set_status("SAVED");
		reply("OK SAVED\n");
		return;
	}

	reply("ERR CMD\n");
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  MX_GPIO_Init();
  /* USER CODE BEGIN 2 */

  my_gpio_init_pin(GPIOD, GPIO_PIN_13, MY_GPIO_MODE_OUTPUT_PP, MY_GPIO_NOPULL);
  my_gpio_init_pin(GPIOD, GPIO_PIN_14, MY_GPIO_MODE_OUTPUT_PP, MY_GPIO_NOPULL);
  my_gpio_init_pin(GPIOD, GPIO_PIN_15, MY_GPIO_MODE_OUTPUT_PP, MY_GPIO_NOPULL);
  my_gpio_init_pin(GPIOC, GPIO_PIN_15, MY_GPIO_MODE_INPUT, MY_GPIO_PULLUP);

  my_uart_init(9600);
  my_uart_set_mode(MY_UART_MODE_POLL);

  board_i2c_init();
  ssd1306_init();

  password_reset_default();
  if (eeprom_password_load(password, PASSWORD_MAX_LEN) < 0) {
	  password_reset_default();
	  (void)eeprom_password_save(password);
  }

  index_of_input = 0;
  index_pos = 0;
  prev_index = 0;
  attempts = 0;
  curr_lock_state = START_ENTER_COMBINATION;
  curr_programm_mode = NON_INTERRAPTING_MODE;
  start_time_wait = 0;
  start_time_attempts_end = 0;
  start_time_await = 0;
  cmd_len = 0;
  typed_clear();
  set_status("WAIT");
  refresh_display();

  reply("READY\n");

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	  btn_event_t ev = process_button();
	  uint32_t curr_tick_rate = HAL_GetTick();
	  char c;

	  if (ev == BTN_RELEASE) {
		  if (curr_programm_mode == NON_INTERRAPTING_MODE) {
			  curr_programm_mode = INTERRAPTING_MODE;
			  my_uart_set_mode(MY_UART_MODE_IT);
			  reply("MODE IT\n");
		  } else {
			  my_uart_set_mode(MY_UART_MODE_POLL);
			  curr_programm_mode = NON_INTERRAPTING_MODE;
			  reply("MODE POLL\n");
		  }
		  display_dirty = 1;
	  }

	  while (my_uart_try_getc(&c)) {
		  if (c == '\r') {
			  continue;
		  }
		  if (c == '\n') {
			  cmd_buf[cmd_len] = '\0';
			  handle_command(cmd_buf);
			  cmd_len = 0;
		  } else if (cmd_len + 1u < CMD_BUF_SIZE) {
			  cmd_buf[cmd_len++] = c;
		  } else {
			  cmd_len = 0;
		  }
	  }

	  switch (curr_lock_state) {
	  case START_ENTER_COMBINATION:
		  if (index_pos != 0 && index_pos == prev_index && start_time_await == 0) {
			  start_time_await = HAL_GetTick();
		  }
		  if (index_pos != 0 && index_pos == prev_index &&
		      curr_tick_rate - start_time_await >= MAX_WAIT_TIME) {
			  curr_lock_state = TIMEOUT;
			  start_time_await = 0;
			  start_time_wait = HAL_GetTick();
			  turn_on_only_orange();
			  typed_clear();
			  index_pos = 0;
			  set_status("TIMEOUT");
			  reply("STATUS TIMEOUT\n");
		  }
		  break;

	  case INCORRECT_NUM:
		  /* Красный коротко, но попытка «занята» дольше — остаток Unlock не считается. */
		  if (curr_tick_rate - start_time_wait >= 300) {
			  turn_off_red();
		  }
		  if (curr_tick_rate - start_time_wait >= 3500) {
			  curr_lock_state = START_ENTER_COMBINATION;
			  set_status("WAIT");
		  }
		  break;

	  case CODE_CORRECT:
		  if (curr_tick_rate - start_time_wait >= 2000) {
			  turn_off_green();
			  typed_clear();
			  curr_lock_state = START_ENTER_COMBINATION;
			  set_status("WAIT");
		  }
		  break;

	  case CORRECT_SINGLE_CODE:
		  if (curr_tick_rate - start_time_wait >= 300) {
			  turn_off_orange();
			  curr_lock_state = START_ENTER_COMBINATION;
			  set_status("WAIT");
		  }
		  break;

	  case ALL_ATTEMPTS_END_LIGHT_OFF:
		  turn_off_red();
		  if (curr_tick_rate - start_time_attempts_end >= 300) {
			  start_time_attempts_end = HAL_GetTick();
			  curr_lock_state = ALL_ATTEMPTS_END_LIGHT_ON;
		  }
		  if (curr_tick_rate - start_time_wait >= 5000) {
			  turn_off_red();
			  curr_lock_state = START_ENTER_COMBINATION;
			  set_status("WAIT");
		  }
		  break;

	  case ALL_ATTEMPTS_END_LIGHT_ON:
		  turn_on_red();
		  if (curr_tick_rate - start_time_attempts_end >= 300) {
			  start_time_attempts_end = HAL_GetTick();
			  curr_lock_state = ALL_ATTEMPTS_END_LIGHT_OFF;
		  }
		  if (curr_tick_rate - start_time_wait >= 5000) {
			  turn_off_red();
			  curr_lock_state = START_ENTER_COMBINATION;
			  set_status("WAIT");
		  }
		  break;

	  case TIMEOUT:
		  if (curr_tick_rate - start_time_wait >= 3000) {
			  turn_off_orange();
			  index_pos = 0;
			  curr_lock_state = START_ENTER_COMBINATION;
			  set_status("WAIT");
		  }
		  break;

	  default:
		  break;
	  }

	  if (display_dirty) {
		  refresh_display();
	  }
  }
  /* USER CODE END 3 */
}

void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  HAL_GPIO_WritePin(GPIOD, GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15, GPIO_PIN_RESET);

  GPIO_InitStruct.Pin = GPIO_PIN_15;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }
}

#ifdef  USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
  (void)file;
  (void)line;
}
#endif /* USE_FULL_ASSERT */
