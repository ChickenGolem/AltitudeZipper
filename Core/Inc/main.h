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
#include "stm32u0xx_hal.h"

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
#define button_Pin GPIO_PIN_13
#define button_GPIO_Port GPIOC
#define RB_TK_MSMENT_Pin GPIO_PIN_0
#define RB_TK_MSMENT_GPIO_Port GPIOA
#define RB_TK_MSMENT_EXTI_IRQn EXTI0_1_IRQn
#define POT_IN_Pin GPIO_PIN_1
#define POT_IN_GPIO_Port GPIOA
#define V_ctrl_Pin GPIO_PIN_3
#define V_ctrl_GPIO_Port GPIOA
#define TH_LED_Pin GPIO_PIN_4
#define TH_LED_GPIO_Port GPIOA
#define EPD_RST_Pin GPIO_PIN_10
#define EPD_RST_GPIO_Port GPIOB
#define EPD_BUSY_Pin GPIO_PIN_8
#define EPD_BUSY_GPIO_Port GPIOA
#define RST_MAX_MIN_Pin GPIO_PIN_9
#define RST_MAX_MIN_GPIO_Port GPIOA
#define RST_MAX_MIN_EXTI_IRQn EXTI4_15_IRQn
#define BMP_nCS_Pin GPIO_PIN_10
#define BMP_nCS_GPIO_Port GPIOA
#define EPD_DC_Pin GPIO_PIN_4
#define EPD_DC_GPIO_Port GPIOB
#define EPD_CS_Pin GPIO_PIN_5
#define EPD_CS_GPIO_Port GPIOB
#define BMP585_INT_Pin GPIO_PIN_8
#define BMP585_INT_GPIO_Port GPIOB
#define BMP585_INT_EXTI_IRQn EXTI4_15_IRQn

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
