/*
 * hm10.h
 *
 * Driver del modulo HM-10 (BLE 4.0, CC2541) usado como puente UART transparente.
 *
 * Responsabilidad: solo transporte. Recibe un bloque de bytes y lo transmite
 * por la UART asignada, sin bloquear (HAL_UART_Transmit_IT). No conoce el
 * formato de las tramas ni el estado del sistema: eso es de task_comm.
 *
 * El modulo se configura una unica vez a mano con comandos AT (nombre, rol
 * periferico, baud rate), por eso el driver no envia comandos AT.
 */

#ifndef HM10_H_
#define HM10_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/
#include <stdbool.h>
#include <stdint.h>

#include "main.h"

/********************** macros ***********************************************/
/* Tamano maximo de un bloque a transmitir (una linea de texto con \r\n) */
#define HM10_TX_BUFFER_SIZE		(64u)

/********************** typedef **********************************************/
typedef enum hm10_status {HM10_OK,
						  HM10_BUSY,
						  HM10_ERROR} hm10_status_t;

/********************** external data declaration ****************************/

/********************** external functions declaration ***********************/
/* Inicializa el driver sobre la UART definida en board.h (HM10_HUART) */
void hm10_init(void);

/* Copia el bloque al buffer interno e inicia la transmision no bloqueante.
 * Devuelve HM10_BUSY si hay una transmision en curso. */
hm10_status_t hm10_write(const char *p_data, uint16_t length);

/* true mientras la UART esta transmitiendo el ultimo bloque */
bool hm10_is_busy(void);

/* true si la ultima transmision termino con error (se limpia al leerlo) */
bool hm10_get_error(void);

/* Cancela una transmision en curso (usado ante timeout) */
void hm10_abort(void);

/* Llamadas desde los callbacks de la HAL (app_it.c) */
void hm10_tx_cplt_callback(UART_HandleTypeDef *huart);
void hm10_error_callback(UART_HandleTypeDef *huart);

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* HM10_H_ */

/********************** end of file ******************************************/
