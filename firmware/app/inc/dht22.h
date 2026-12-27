/*
 * dht22.h
 *
 * Driver del sensor DHT22 (AM2302), bus de un hilo con pull-up externo de
 * 10 kOhm a 3,3 V. Lectura no bloqueante con TIM3 en input capture (1 MHz).
 *
 * Responsabilidad: solo adquisicion. Devuelve la palabra cruda de 16 bits
 * que pide el llamador (humedad x10, o temperatura x10 con el bit 15 como
 * signo). La conversion a unidades fisicas la hace task_system.
 */

#ifndef DHT22_H_
#define DHT22_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/
#include <stdbool.h>
#include <stdint.h>

#include "main.h"

/********************** macros ***********************************************/
/* El DHT22 no admite lecturas mas seguidas que cada 2 s */
#define DHT22_MIN_PERIOD_MS		(2000ul)

/********************** typedef **********************************************/
typedef enum dht22_id {DHT22_ID_HUM,	/* PA6, TIM3_CH1 */
					   DHT22_ID_TEMP,	/* PA7, TIM3_CH2 */
					   DHT22_ID_QTY} dht22_id_t;

/* Palabra que se devuelve de la trama de 40 bits */
typedef enum dht22_word {DHT22_WORD_HUMIDITY,
						 DHT22_WORD_TEMPERATURE} dht22_word_t;

/********************** external data declaration ****************************/

/********************** external functions declaration ***********************/
void dht22_init(void);

/* Inicia una lectura. false si hay otra en curso o no pasaron 2 s. */
bool dht22_start(dht22_id_t id);

/* Avanza la maquina de estados (llamar cada 1 mS mientras haya lectura).
 * Devuelve true cuando la lectura termino, bien o con error. */
bool dht22_update(void);

/* Palabra cruda de la ultima lectura; false si hubo error o checksum invalido */
bool dht22_get_raw(dht22_word_t word, uint16_t *p_raw);

/* Llamado desde HAL_TIM_IC_CaptureCallback (app_it.c) */
void dht22_capture_callback(TIM_HandleTypeDef *htim);

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* DHT22_H_ */

/********************** end of file ******************************************/
