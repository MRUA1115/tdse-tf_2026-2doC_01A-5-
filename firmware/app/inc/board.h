/*
 * Copyright (c) 2026 Juan Manuel Cruz <jcruz@fi.uba.ar>.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its
 *    contributors may be used to endorse or promote products derived from
 *    this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
 * STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING
 * IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 * @author : Juan Manuel Cruz <jcruz@fi.uba.ar> <jcruz@frba.utn.edu.ar>
 */

#ifndef BOARD_H_
#define BOARD_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/

/********************** macros ***********************************************/
#define ZERO				(0)

#define NUCLEO_F103RC		(0)
#define NUCLEO_F303K8		(1)
#define NUCLEO_F401RE		(2)
#define NUCLEO_F446RE		(3)
#define NUCLEO_F413ZH		(4)
#define NUCLEO_F429ZI		(5)
#define NUCLEO_F439ZI		(6)
#define NUCLEO_F767ZI		(7)
#define STM32F407G_DISC1	(8)
#define STM32F429I_DISC1	(9)

#define BOARD (NUCLEO_F103RC)

/* STM32 Nucleo Boards - 32 Pins */
#if (BOARD == NUCLEO_F303K8)

#endif

/* STM32 Nucleo Boards - 64 Pins */
#if ((BOARD == NUCLEO_F103RC) || (BOARD == NUCLEO_F401RE) || (BOARD == NUCLEO_F446RE))

#define BTN_A_PIN		B1_Pin
#define BTN_A_PORT		B1_GPIO_Port
#define BTN_A_PRESSED	GPIO_PIN_RESET
#define BTN_A_HOVER		GPIO_PIN_SET

#define BTN_PRESSED		BTN_A_PRESSED
#define BTN_HOVER		BTN_A_HOVER

#define LED_A_PIN		LD2_Pin
#define LED_A_PORT		LD2_GPIO_Port
#define LED_A_ON		GPIO_PIN_SET
#define LED_A_OFF		GPIO_PIN_RESET

#define LED_ON			LED_A_ON
#define LED_OFF			LED_A_OFF

/* ---- Sistema de Riego Inteligente: interfaz de usuario ---------------- */
/* Botones y DIPs contra GND con pull-up interno: activos en bajo */
#define BTN_NEXT_PIN		BTN_NEXT_Pin
#define BTN_NEXT_PORT		BTN_NEXT_GPIO_Port
#define BTN_NEXT_PRESSED	GPIO_PIN_RESET
#define BTN_NEXT_HOVER		GPIO_PIN_SET

#define BTN_OK_PIN			BTN_OK_Pin
#define BTN_OK_PORT			BTN_OK_GPIO_Port
#define BTN_OK_PRESSED		GPIO_PIN_RESET
#define BTN_OK_HOVER		GPIO_PIN_SET

#define BTN_BACK_PIN		BTN_BACK_Pin
#define BTN_BACK_PORT		BTN_BACK_GPIO_Port
#define BTN_BACK_PRESSED	GPIO_PIN_RESET
#define BTN_BACK_HOVER		GPIO_PIN_SET

/* Pulsador enclavado SET_UP: PRESSED = enclavado (modo SET_UP) */
#define SW_SETUP_PIN		BTN_SETUP_Pin
#define SW_SETUP_PORT		BTN_SETUP_GPIO_Port
#define SW_SETUP_PRESSED	GPIO_PIN_RESET
#define SW_SETUP_HOVER		GPIO_PIN_SET

/* DIP ON/OFF: PRESSED = sistema encendido */
#define DIP_POWER_PIN		DIP_POWER_Pin
#define DIP_POWER_PORT		DIP_POWER_GPIO_Port
#define DIP_POWER_PRESSED	GPIO_PIN_RESET
#define DIP_POWER_HOVER		GPIO_PIN_SET

/* DIP MAN/AUTO: PRESSED = modo AUTOMATICO */
#define DIP_MODE_PIN		DIP_MODE_Pin
#define DIP_MODE_PORT		DIP_MODE_GPIO_Port
#define DIP_MODE_PRESSED	GPIO_PIN_RESET
#define DIP_MODE_HOVER		GPIO_PIN_SET

/* ---- Sistema de Riego Inteligente: actuadores (activos en alto) -------- */
#define VALVE_WATER_PIN		VALVE_RIEGO_Pin
#define VALVE_WATER_PORT	VALVE_RIEGO_GPIO_Port
#define VALVE_WATER_ON		GPIO_PIN_SET
#define VALVE_WATER_OFF		GPIO_PIN_RESET

#define VALVE_SOLUTION_PIN	VALVE_SOL_Pin
#define VALVE_SOLUTION_PORT	VALVE_SOL_GPIO_Port
#define VALVE_SOLUTION_ON	GPIO_PIN_SET
#define VALVE_SOLUTION_OFF	GPIO_PIN_RESET

#define FAN_PIN				FAN_Pin
#define FAN_PORT			FAN_GPIO_Port
#define FAN_ON				GPIO_PIN_SET
#define FAN_OFF				GPIO_PIN_RESET

#define LAMP_PIN			LAMP_Pin
#define LAMP_PORT			LAMP_GPIO_Port
#define LAMP_ON				GPIO_PIN_SET
#define LAMP_OFF			GPIO_PIN_RESET

/* Buzzer activo (se supone activo hasta comprarlo) */
#define BUZZER_PIN			BUZZER_Pin
#define BUZZER_PORT			BUZZER_GPIO_Port
#define BUZZER_ON			GPIO_PIN_SET
#define BUZZER_OFF			GPIO_PIN_RESET

/* ---- Sistema de Riego Inteligente: sensores digitales ------------------ */
#define DHT22_HUM_PIN		DHT22_HUM_Pin
#define DHT22_HUM_PORT		DHT22_HUM_GPIO_Port
#define DHT22_TEMP_PIN		DHT22_TEMP_Pin
#define DHT22_TEMP_PORT		DHT22_TEMP_GPIO_Port

#define US_TRIG_WATER_PIN		US_TRIG_AGUA_Pin
#define US_TRIG_WATER_PORT		US_TRIG_AGUA_GPIO_Port
#define US_ECHO_WATER_PIN		US_ECHO_AGUA_Pin
#define US_ECHO_WATER_PORT		US_ECHO_AGUA_GPIO_Port
#define US_TRIG_SOLUTION_PIN	US_TRIG_SOL_Pin
#define US_TRIG_SOLUTION_PORT	US_TRIG_SOL_GPIO_Port
#define US_ECHO_SOLUTION_PIN	US_ECHO_SOL_Pin
#define US_ECHO_SOLUTION_PORT	US_ECHO_SOL_GPIO_Port

#endif

/* STM32 Nucleo Boards - 144 Pins */
#if ((BOARD == NUCLEO_F413ZH) || (BOARD == NUCLEO_F429ZI) || (BOARD == NUCLEO_F439ZI) || (BOARD == NUCLEO_F767ZI))

#define BTN_A_PIN		USER_Btn_Pin
#define BTN_A_PORT		USER_Btn_GPIO_Port
#define BTN_A_PRESSED	GPIO_PIN_SET
#define BTN_A_HOVER		GPIO_PIN_RESET

#define LED_A_PIN		LD1_Pin
#define LED_A_PORT		LD1_GPIO_Port
#define LED_A_ON		GPIO_PIN_SET
#define LED_A_OFF		GPIO_PIN_RESET

#endif

/* STM32 Discovery Kits */
#if ((BOARD == STM32F407G_DISC1) || (BOARD == STM32F429I_DISC1))

#define BTN_A_PIN		B1_Pin
#define BTN_A_PORT		B1_GPIO_Port
#define BTN_A_PRESSED	GPIO_PIN_SET
#define BTN_A_HOVER		GPIO_PIN_RESET

#define LED_A_PIN		LD3_Pin
#define LED_A_PORT		LD3_GPIO_Port
#define LED_A_ON		GPIO_PIN_SET
#define LED_A_OFF		GPIO_PIN_RESET

#endif

/* Modulo HM-10 (BLE): va en USART1 (PA9 TX / PA10 RX, 9600 baud).
 * PROVISORIO: mientras no este el modulo se usa huart2 (ST-LINK VCP,
 * 115200 baud) para ver las tramas en una terminal de la PC.
 * Con el HM-10 conectado, cambiar a huart1. */
#define HM10_HUART			huart2

/********************** typedef **********************************************/

/********************** external data declaration ****************************/

/********************** external functions declaration ***********************/

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* BOARD_H_ */

/********************** end of file ******************************************/
