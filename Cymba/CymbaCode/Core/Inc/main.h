/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include "stm32g4xx_hal.h"
#include "stm32g4xx_ll_crc.h"
#include "stm32g4xx_ll_bus.h"
#include "stm32g4xx_ll_cortex.h"
#include "stm32g4xx_ll_rcc.h"
#include "stm32g4xx_ll_system.h"
#include "stm32g4xx_ll_utils.h"
#include "stm32g4xx_ll_pwr.h"
#include "stm32g4xx_ll_gpio.h"
#include "stm32g4xx_ll_dma.h"

#include "stm32g4xx_ll_exti.h"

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

void HAL_TIM_MspPostInit(TIM_HandleTypeDef *htim);

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define DIR_B_Pin GPIO_PIN_0
#define DIR_B_GPIO_Port GPIOA
#define VCP_TX_Pin GPIO_PIN_2
#define VCP_TX_GPIO_Port GPIOA
#define VCP_RX_Pin GPIO_PIN_3
#define VCP_RX_GPIO_Port GPIOA
#define EN_B_Pin GPIO_PIN_6
#define EN_B_GPIO_Port GPIOA
#define EN_A_Pin GPIO_PIN_10
#define EN_A_GPIO_Port GPIOB
#define TIVA_INT_Pin GPIO_PIN_6
#define TIVA_INT_GPIO_Port GPIOC
#define TIVA_INT_EXTI_IRQn EXTI9_5_IRQn
#define BUMP_LEFT_Pin GPIO_PIN_8
#define BUMP_LEFT_GPIO_Port GPIOC
#define BUMP_LEFT_EXTI_IRQn EXTI9_5_IRQn
#define BUMP_RIGHT_Pin GPIO_PIN_9
#define BUMP_RIGHT_GPIO_Port GPIOC
#define BUMP_RIGHT_EXTI_IRQn EXTI9_5_IRQn
#define DIR_A_Pin GPIO_PIN_4
#define DIR_A_GPIO_Port GPIOB
#define MOT_STDBY_Pin GPIO_PIN_6
#define MOT_STDBY_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

// Virtual Addresses for eeprom variables
#define VIRT_ADDR_KP  0x1001
#define VIRT_ADDR_KI  0x1002
#define VIRT_ADDR_KD  0x1003

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
