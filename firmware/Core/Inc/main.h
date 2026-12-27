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
#include "stm32f1xx_hal.h"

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
#define B1_Pin GPIO_PIN_13
#define B1_GPIO_Port GPIOC
#define B1_EXTI_IRQn EXTI15_10_IRQn
#define PH_ADC_Pin GPIO_PIN_0
#define PH_ADC_GPIO_Port GPIOA
#define LDR_ADC_Pin GPIO_PIN_1
#define LDR_ADC_GPIO_Port GPIOA
#define USART_TX_Pin GPIO_PIN_2
#define USART_TX_GPIO_Port GPIOA
#define USART_RX_Pin GPIO_PIN_3
#define USART_RX_GPIO_Port GPIOA
#define LD2_Pin GPIO_PIN_5
#define LD2_GPIO_Port GPIOA
#define DHT22_HUM_Pin GPIO_PIN_6
#define DHT22_HUM_GPIO_Port GPIOA
#define DHT22_TEMP_Pin GPIO_PIN_7
#define DHT22_TEMP_GPIO_Port GPIOA
#define BTN_BACK_Pin GPIO_PIN_5
#define BTN_BACK_GPIO_Port GPIOC
#define US_ECHO_AGUA_Pin GPIO_PIN_10
#define US_ECHO_AGUA_GPIO_Port GPIOB
#define US_ECHO_SOL_Pin GPIO_PIN_11
#define US_ECHO_SOL_GPIO_Port GPIOB
#define BTN_SETUP_Pin GPIO_PIN_12
#define BTN_SETUP_GPIO_Port GPIOB
#define VALVE_RIEGO_Pin GPIO_PIN_13
#define VALVE_RIEGO_GPIO_Port GPIOB
#define VALVE_SOL_Pin GPIO_PIN_14
#define VALVE_SOL_GPIO_Port GPIOB
#define BTN_OK_Pin GPIO_PIN_6
#define BTN_OK_GPIO_Port GPIOC
#define BUZZER_Pin GPIO_PIN_7
#define BUZZER_GPIO_Port GPIOC
#define BTN_NEXT_Pin GPIO_PIN_8
#define BTN_NEXT_GPIO_Port GPIOC
#define FAN_Pin GPIO_PIN_8
#define FAN_GPIO_Port GPIOA
#define HM10_TX_Pin GPIO_PIN_9
#define HM10_TX_GPIO_Port GPIOA
#define HM10_RX_Pin GPIO_PIN_10
#define HM10_RX_GPIO_Port GPIOA
#define LAMP_Pin GPIO_PIN_11
#define LAMP_GPIO_Port GPIOA
#define TMS_Pin GPIO_PIN_13
#define TMS_GPIO_Port GPIOA
#define TCK_Pin GPIO_PIN_14
#define TCK_GPIO_Port GPIOA
#define DIP_POWER_Pin GPIO_PIN_10
#define DIP_POWER_GPIO_Port GPIOC
#define DIP_MODE_Pin GPIO_PIN_11
#define DIP_MODE_GPIO_Port GPIOC
#define SWO_Pin GPIO_PIN_3
#define SWO_GPIO_Port GPIOB
#define US_TRIG_AGUA_Pin GPIO_PIN_4
#define US_TRIG_AGUA_GPIO_Port GPIOB
#define US_TRIG_SOL_Pin GPIO_PIN_5
#define US_TRIG_SOL_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
