/*
 * task_comm_attribute.h
 *
 * Datos de task_comm: telemetria unidireccional placa -> telefono por el HM-10.
 *
 * Protocolo (lineas de texto ASCII terminadas en \r\n, <= 64 bytes):
 *   Estado: EST;M=AUTO;H=41;T=24.5;PH=6.80;L=53;NA=80;NS=35
 *           (un "-" indica una medicion todavia no disponible)
 *   Aviso : AVISO;TANQUE_AGUA_BAJO | AVISO;TANQUE_SOLUCION_BAJO | AVISO;TANQUES_OK
 */

#ifndef TASK_COMM_ATTRIBUTE_H_
#define TASK_COMM_ATTRIBUTE_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/
#include <stdbool.h>
#include <stdint.h>

#include "hm10.h"
#include "task_system_attribute.h"

/********************** macros ***********************************************/
/* Reenvio periodico del ultimo estado, para que un telefono que se conecta
 * tarde vea datos sin esperar a la proxima lectura de sensores */
#define COMM_HEARTBEAT_MS		(5000ul)

/* Separacion minima entre dos lineas de estado: evita saturar el enlace BLE
 * (9600 baud) cuando un sensor se lee en forma continua */
#define COMM_STATUS_MIN_PERIOD_MS	(1000ul)

/* Tiempo maximo de una transmision: 64 bytes a 9600 baud tardan ~67 mS */
#define COMM_TX_TIMEOUT_MS		(200ul)

/********************** typedef **********************************************/
/* Events to excite Task Comm (avisos puntuales que publica task_system) */
typedef enum task_comm_ev {EV_COMM_IDLE,
						   EV_COMM_ALARM_WATER_LOW,
						   EV_COMM_ALARM_SOLUTION_LOW,
						   EV_COMM_ALARM_TANKS_OK} task_comm_ev_t;

/* State of Task Comm */
typedef enum task_comm_st {ST_COMM_IDLE,
						   ST_COMM_SENDING} task_comm_st_t;

typedef struct
{
	uint32_t			tick;			/* cuenta regresiva del heartbeat */
	uint32_t			tx_tick;		/* cuenta regresiva del timeout de TX */
	uint32_t			status_tick;	/* cuenta regresiva entre lineas de estado */
	task_comm_st_t		state;
	task_comm_ev_t		event;
	bool				flag;
	/* Ultimo estado publicado por task_system */
	bool				status_valid;
	bool				status_pending;
	task_system_st_t	mode;
	system_measures_t	measures;
	/* Linea en transmision */
	char				line[HM10_TX_BUFFER_SIZE];
	uint32_t			lines_sent;
	uint32_t			tx_errors;
} task_comm_dta_t;

/********************** external data declaration ****************************/
extern task_comm_dta_t task_comm_dta;

/********************** external functions declaration ***********************/

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* TASK_COMM_ATTRIBUTE_H_ */

/********************** end of file ******************************************/
