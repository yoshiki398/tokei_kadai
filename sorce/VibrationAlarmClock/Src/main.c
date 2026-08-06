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
#include "rtc.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "lcd.h"
#include "rtc_app.h"
#include "app_input.h"
#include <stdio.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define DISPLAY_UPDATE_PERIOD_MS    (1000U)
#define LCD_LINE_BUFFER_SIZE        (17U)
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
static InputEvent_t input_event;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
static bool DisplayCurrentTime(void);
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
	uint32_t display_update_tick;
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
  MX_RTC_Init();
  MX_TIM2_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
	//HAL_GPIO_WritePin(ERROR_LED_GPIO_Port, ERROR_LED_Pin, GPIO_PIN_SET); #LED3点灯確認
	if (LCD_Init() == false) {
		HAL_GPIO_WritePin(
		ERROR_LED_GPIO_Port,
		ERROR_LED_Pin, GPIO_PIN_SET);

		Error_Handler();
	}

	if (RTC_APP_Init() == false) {
		LCD_WriteLine(0U, "RTC ERROR");
		LCD_WriteLine(1U, "");

		Error_Handler();
	}

	if (DisplayCurrentTime() == false) {
		LCD_WriteLine(0U, "RTC ERROR");
		LCD_WriteLine(1U, "");

		Error_Handler();
	}
	if (APP_INPUT_Init() == false) {
		Error_Handler();
	}

	display_update_tick = HAL_GetTick();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
	while (1) {

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

		APP_INPUT_Task();

		input_event = APP_INPUT_GetEvent();

		if (input_event == INPUT_EVENT_MODE_PRESS) {
			HAL_GPIO_WritePin(
			ERROR_LED_GPIO_Port,
			ERROR_LED_Pin, GPIO_PIN_SET);
		} else if (input_event == INPUT_EVENT_UP_PRESS) {
			HAL_GPIO_WritePin(
			ERROR_LED_GPIO_Port,
			ERROR_LED_Pin, GPIO_PIN_RESET);
		}
		else if (input_event == INPUT_EVENT_DOWN_PRESS)
		{
		    HAL_GPIO_TogglePin(
		        ERROR_LED_GPIO_Port,
		        ERROR_LED_Pin
		    );
		}
		else if (input_event == INPUT_EVENT_MODE_LONG_PRESS)
		{
		    HAL_GPIO_WritePin(
		        ERROR_LED_GPIO_Port,
		        ERROR_LED_Pin,
		        GPIO_PIN_SET
		    );
		}
		else if (input_event == INPUT_EVENT_UP_DOWN_LONG_PRESS)
		{
		    HAL_GPIO_WritePin(
		        ERROR_LED_GPIO_Port,
		        ERROR_LED_Pin,
		        GPIO_PIN_RESET
		    );
		}
		else if (input_event == INPUT_EVENT_SLIDE_ON)
		{
		    HAL_GPIO_WritePin(
		        ERROR_LED_GPIO_Port,
		        ERROR_LED_Pin,
		        GPIO_PIN_SET
		    );
		}
		else if (input_event == INPUT_EVENT_SLIDE_OFF)
		{
		    HAL_GPIO_WritePin(
		        ERROR_LED_GPIO_Port,
		        ERROR_LED_Pin,
		        GPIO_PIN_RESET
		    );
		}
		else {
			/* その他のイベントでは何もしない */
		}

		if ((HAL_GetTick() - display_update_tick) >= DISPLAY_UPDATE_PERIOD_MS) {
			display_update_tick = HAL_GetTick();

			if (DisplayCurrentTime() == false) {
				LCD_WriteLine(0U, "RTC ERROR");
				LCD_WriteLine(1U, "");

				Error_Handler();
			}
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
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI|RCC_OSCILLATORTYPE_LSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.LSIState = RCC_LSI_ON;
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
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_RTC;
  PeriphClkInit.RTCClockSelection = RCC_RTCCLKSOURCE_LSI;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
/**
 * @brief RTC現在時刻をLCDへ表示する
 * @return true 表示成功
 * @return false RTC時刻取得失敗
 */
static bool DisplayCurrentTime(void) {
	RTC_APP_Time current_time;
	char time_text[LCD_LINE_BUFFER_SIZE];
	int32_t result;

	if (RTC_APP_GetTime(&current_time) == false) {
		return false;
	}

	result = snprintf(time_text, sizeof(time_text), "%02u:%02u:%02u",
			(unsigned int) current_time.hour,
			(unsigned int) current_time.minute,
			(unsigned int) current_time.second);

	if ((result < 0) || (result >= (int32_t) sizeof(time_text))) {
		return false;
	}

	LCD_WriteLine(0U, "ALARM:NOT SET");
	LCD_WriteLine(1U, time_text);

	return true;
}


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
	while (1) {
	}
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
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
