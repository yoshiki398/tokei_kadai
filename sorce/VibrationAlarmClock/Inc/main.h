/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f3xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define MCO_Pin GPIO_PIN_0
#define MCO_GPIO_Port GPIOF
#define LCD_RS_Pin GPIO_PIN_1
#define LCD_RS_GPIO_Port GPIOA
#define VCP_TX_Pin GPIO_PIN_2
#define VCP_TX_GPIO_Port GPIOA
#define LCD_E_Pin GPIO_PIN_4
#define LCD_E_GPIO_Port GPIOA
#define LCD_D4_Pin GPIO_PIN_5
#define LCD_D4_GPIO_Port GPIOA
#define LCD_D5_Pin GPIO_PIN_6
#define LCD_D5_GPIO_Port GPIOA
#define LCD_D6_Pin GPIO_PIN_7
#define LCD_D6_GPIO_Port GPIOA
#define LCD_D7_Pin GPIO_PIN_0
#define LCD_D7_GPIO_Port GPIOB
#define MODE_SW_Pin GPIO_PIN_1
#define MODE_SW_GPIO_Port GPIOB
#define MODE_SW_EXTI_IRQn EXTI1_IRQn
#define SWDIO_Pin GPIO_PIN_13
#define SWDIO_GPIO_Port GPIOA
#define SWCLK_Pin GPIO_PIN_14
#define SWCLK_GPIO_Port GPIOA
#define VCP_RX_Pin GPIO_PIN_15
#define VCP_RX_GPIO_Port GPIOA
#define ERROR_LED_Pin GPIO_PIN_3
#define ERROR_LED_GPIO_Port GPIOB
#define UP_SW_Pin GPIO_PIN_4
#define UP_SW_GPIO_Port GPIOB
#define UP_SW_EXTI_IRQn EXTI4_IRQn
#define DOWN_SW_Pin GPIO_PIN_5
#define DOWN_SW_GPIO_Port GPIOB
#define DOWN_SW_EXTI_IRQn EXTI9_5_IRQn
#define ARARM_SW_Pin GPIO_PIN_6
#define ARARM_SW_GPIO_Port GPIOB
#define ARARM_SW_EXTI_IRQn EXTI9_5_IRQn

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
