/*
 * ultrasonic.h
 *
 * Driver de los sensores de ultrasonido (HC-SR04 / JSN-SR04T) que miden la
 * distancia a la superficie del liquido de cada tanque.
 * TRIG por GPIO (pulso de 10 uS) y ECHO por TIM2 en input capture (1 MHz).
 *
 * Responsabilidad: solo adquisicion. Devuelve el ancho del pulso de ECHO en
 * uS (tiempo de ida y vuelta del sonido). La conversion a distancia, altura
 * y volumen la hace task_system.
 */

#ifndef ULTRASONIC_H_
#define ULTRASONIC_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/
#include <stdbool.h>
#include <stdint.h>

#include "main.h"

/********************** macros ***********************************************/
/* Separacion minima entre mediciones (de cualquiera de los dos sensores), para
 * que el eco de uno no lo reciba el otro. La hoja de datos pide >= 60 mS. */
#define ULTRASONIC_MIN_PERIOD_MS	(60ul)

/********************** typedef **********************************************/
typedef enum ultrasonic_id {ULTRASONIC_ID_WATER,	/* TRIG PB4, ECHO PB10 (TIM2_CH3) */
							ULTRASONIC_ID_SOLUTION,	/* TRIG PB5, ECHO PB11 (TIM2_CH4) */
							ULTRASONIC_ID_QTY} ultrasonic_id_t;

/********************** external data declaration ****************************/

/********************** external functions declaration ***********************/
void ultrasonic_init(void);

/* Dispara una medicion. false si hay otra en curso o no paso el periodo minimo. */
bool ultrasonic_start(ultrasonic_id_t id);

/* Avanza la maquina de estados (llamar cada 1 mS mientras haya medicion).
 * Devuelve true cuando la medicion termino, bien o con error (sin eco). */
bool ultrasonic_update(void);

/* Ancho del eco en uS de la ultima medicion; false si no hubo eco */
bool ultrasonic_get_raw(uint16_t *p_echo_us);

/* Llamado desde HAL_TIM_IC_CaptureCallback (app_it.c) */
void ultrasonic_capture_callback(TIM_HandleTypeDef *htim);

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* ULTRASONIC_H_ */

/********************** end of file ******************************************/
