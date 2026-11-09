/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <ctype.h>
#include <stdlib.h>
#include "button.h"
#include "led.h"
#include "lock.h"
#include "my_gpio.h"
#include "my_uart.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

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

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  /* USER CODE BEGIN 2 */

  my_gpio_init_pin(GPIOD, GPIO_PIN_13, MY_GPIO_MODE_OUTPUT_PP, MY_GPIO_NOPULL);
  my_gpio_init_pin(GPIOD, GPIO_PIN_14, MY_GPIO_MODE_OUTPUT_PP, MY_GPIO_NOPULL);
  my_gpio_init_pin(GPIOD, GPIO_PIN_15, MY_GPIO_MODE_OUTPUT_PP, MY_GPIO_NOPULL);
  my_gpio_init_pin(GPIOC, GPIO_PIN_15, MY_GPIO_MODE_INPUT, MY_GPIO_PULLUP);

  my_uart_init(9600);
  my_uart_set_mode(MY_UART_MODE_POLL);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  uint32_t attempts = 0;

  char password[8];
  char new_password[8];

  for (int i = 0; i < 8; i++) {
	  password[i] = (char)('a' + i);
	  new_password[i] = '*';
  }

  uint8_t index_of_input = 0;
  uint8_t index = 0;

  lock_state curr_lock_state = START_ENTER_COMBINATION;
  programm_mode curr_programm_mode = NON_INTERRAPTING_MODE;

  uint32_t start_time_wait = 0;
  uint32_t start_time_attempts_end = 0;
  uint32_t start_time_await = 0;
  uint8_t prev_index = 0;

  char move_to_input_password_message[] = "\nEnter new password.\n";

  char incorrect_new_password_enter[] = "\nInvalid character in new password.\n"
		  "Press '+' to try again.\n";

  char confirm_new_password_message[] = "\nConfirm password change: press 'y'.\n";

  char password_correctly_changed_message[] = "\nPassword changed successfully!\n";

  char password_change_cancelled_message[] = "\nPassword change cancelled.\n";

  char turn_on_interrapting_mode_message[] = "\nInterrupt UART mode enabled.\n";

  char turn_on_non_interrapting_mode_message[] = "\nPolling UART mode enabled.\n";

  char c;


  while (1)
  {
	  btn_event_t ev = process_button();

	  uint32_t curr_tick_rate = HAL_GetTick();
	  uint8_t got_char = 0;

	  if (ev == BTN_RELEASE) {
		  if (curr_programm_mode == NON_INTERRAPTING_MODE) {
			  curr_programm_mode = INTERRAPTING_MODE;
			  my_uart_set_mode(MY_UART_MODE_IT);
			  my_uart_write(turn_on_interrapting_mode_message,
					  sizeof(turn_on_interrapting_mode_message) - 1);
		  } else {
			  my_uart_set_mode(MY_UART_MODE_POLL);
			  curr_programm_mode = NON_INTERRAPTING_MODE;
			  my_uart_write(turn_on_non_interrapting_mode_message,
					  sizeof(turn_on_non_interrapting_mode_message) - 1);
		  }
	  }

	  if (my_uart_try_getc(&c)) {
		  got_char = 1;
		  if (c == '\r' || c == '\n') {
			  my_uart_putc('\n');
		  } else {
			  my_uart_putc(c);
		  }
		  switch (c) {
		  case '+':
			  curr_lock_state = START_ENTER_NEW_COMBINATION;
			  index_of_input = 0;
			  for (int i = 0; i < 8; i++) {
				  new_password[i] = '*';
			  }
			  my_uart_write(move_to_input_password_message,
					  sizeof(move_to_input_password_message) - 1);
			  got_char = 0;
			  break;
		  case '\r':
		  case '\n':
			  if (curr_lock_state == START_ENTER_NEW_COMBINATION && index_of_input > 0) {
				  curr_lock_state = CONFIRM_NEW_COMBINATION;
				  my_uart_write(confirm_new_password_message,
						  sizeof(confirm_new_password_message) - 1);
			  }
			  got_char = 0;
			  break;
		  case 'y':
		  case 'Y':
			  if (curr_lock_state == CONFIRM_NEW_COMBINATION) {
				  my_uart_write(password_correctly_changed_message,
						  sizeof(password_correctly_changed_message) - 1);
				  for (int i = 0; i < 8; i++) {
					  password[i] = new_password[i];
					  new_password[i] = '*';
				  }
				  index = 0;
				  index_of_input = 0;
				  curr_lock_state = START_ENTER_COMBINATION;
				  got_char = 0;
			  }
			  break;
		  default:
			  break;
		  }
	  }

	  switch (curr_lock_state) {
	  	  case START_ENTER_COMBINATION:
	  		  if (got_char) {
	  			  if (password[index] == (char)tolower((unsigned char)c)) {
	  				  start_time_wait = HAL_GetTick();
	  				  turn_on_only_orange();
	  				  curr_lock_state = CORRECT_SINGLE_CODE;
	  				  index++;
	  				  prev_index = index;
	  				  start_time_await = HAL_GetTick();
	  			  } else {
	  				  start_time_wait = HAL_GetTick();
	  				  turn_on_only_red();
	  				  index = 0;
	  				  attempts++;
	  				  curr_lock_state = INCORRECT_NUM;
	  				  if (attempts >= 3) {
	  					  start_time_wait = HAL_GetTick();
	  					  start_time_attempts_end = HAL_GetTick();
	  					  turn_on_only_red();
	  					  attempts = 0;
	  					  curr_lock_state = ALL_ATTEMPTS_END_LIGHT_ON;
	  				  }
	  			  }
	  			  if (index == 8 || (index < 8 && password[index] == '*')) {
	  				  start_time_wait = HAL_GetTick();
	  				  turn_on_only_green();
	  				  attempts = 0;
	  				  index = 0;
	  				  curr_lock_state = CODE_CORRECT;
	  			  }
	  		  }
	  		  if (index != 0 && index == prev_index && start_time_await == 0) {
	  			  start_time_await = HAL_GetTick();
	  		  }
	  		  if (index != 0 && index == prev_index && curr_tick_rate - start_time_await >= MAX_WAIT_TIME) {
	  			  curr_lock_state = TIMEOUT;
	  			  start_time_await = 0;
	  		      start_time_wait = HAL_GetTick();
	  			  turn_on_only_orange();
	  		  }
	  		  break;
	  	  case START_ENTER_NEW_COMBINATION:
	  		  if (got_char) {
	  			  if (!isalnum((unsigned char)c)) {
	  				  curr_lock_state = START_ENTER_COMBINATION;
	  				  index_of_input = 0;
	  				  my_uart_write(incorrect_new_password_enter,
	  						  sizeof(incorrect_new_password_enter) - 1);
	  			  } else {
	  				  char small_reg_char = (char)tolower((unsigned char)c);
	  				  new_password[index_of_input] = small_reg_char;
	  				  index_of_input++;
	  				  if (index_of_input == 8) {
	  					  curr_lock_state = CONFIRM_NEW_COMBINATION;
	  					  my_uart_write(confirm_new_password_message,
	  							  sizeof(confirm_new_password_message) - 1);
	  				  }
	  			  }
	  		  }
	  		  break;
	  	  case CONFIRM_NEW_COMBINATION:
	  		  if (got_char) {
	  			  index_of_input = 0;
	  			  for (int i = 0; i < 8; i++) {
	  				  new_password[i] = '*';
	  			  }
	  			  curr_lock_state = START_ENTER_COMBINATION;
	  			  my_uart_write(password_change_cancelled_message,
	  					  sizeof(password_change_cancelled_message) - 1);
	  		  }
	  		  break;
	  	  case INCORRECT_NUM:
	  		  if (curr_tick_rate - start_time_wait >= 300) {
	  			  turn_off_red();
	  			  curr_lock_state = START_ENTER_COMBINATION;
	  		  }
	  		  break;
	  	  case CODE_CORRECT:
	  		  if (curr_tick_rate - start_time_wait >= 2000) {
	  			  turn_off_green();
	  			  curr_lock_state = START_ENTER_COMBINATION;
	  		  }
	  		  break;
	  	  case CORRECT_SINGLE_CODE:
	  		  if (curr_tick_rate - start_time_wait >= 300) {
	  			  turn_off_orange();
	  			  curr_lock_state = START_ENTER_COMBINATION;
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
	  		  }
	  		  break;
	  	  case TIMEOUT:
	  		  if (curr_tick_rate - start_time_wait >= 3000) {
	  			  turn_off_orange();
	  			  index = 0;
	  			  curr_lock_state = START_ENTER_COMBINATION;
	  		  }
	  		  break;
	  	  case NONE:
	  		  break;

	   }
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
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

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOD, GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15, GPIO_PIN_RESET);

  /*Configure GPIO pin : PC15 */
  GPIO_InitStruct.Pin = GPIO_PIN_15;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pins : PD13 PD14 PD15 */
  GPIO_InitStruct.Pin = GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
