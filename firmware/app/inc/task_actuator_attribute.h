/*
 * task_actuator_attribute.h
 *
 * Datos de task_actuator: electrovalvulas de riego y de solucion, ventilador,
 * lampara y buzzer. Basada en task_actuator del TP3 (Actividad 04).
 */

#ifndef TASK_ACTUATOR_ATTRIBUTE_H_
#define TASK_ACTUATOR_ATTRIBUTE_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/
#include <stdbool.h>
#include <stdint.h>

#include "main.h"

/********************** macros ***********************************************/

/********************** typedef **********************************************/
/* Events to excite Task Actuator
 *   EV_ACT_OFF   : apagar
 *   EV_ACT_ON    : encender fijo
 *   EV_ACT_BEEP  : encendido corto y vuelve a apagado (pitido de tecla)
 *   EV_ACT_ALARM : intermitente hasta EV_ACT_OFF (alarma unica) */
typedef enum task_actuator_ev {EV_ACT_OFF,
							   EV_ACT_ON,
							   EV_ACT_BEEP,
							   EV_ACT_ALARM} task_actuator_ev_t;

/* States of Task Actuator */
typedef enum task_actuator_st {ST_ACT_OFF,
							   ST_ACT_ON,
							   ST_ACT_BEEP,
							   ST_ACT_ALARM_ON,
							   ST_ACT_ALARM_OFF} task_actuator_st_t;

/* Identifier of Task Actuator (mismo orden que task_actuator_cfg_list) */
typedef enum task_actuator_id {ID_VALVE_WATER,
							   ID_VALVE_SOLUTION,
							   ID_FAN,
							   ID_LAMP,
							   ID_BUZZER,
							   ID_ACT_QTY} task_actuator_id_t;

typedef struct
{
	task_actuator_id_t	identifier;
	GPIO_TypeDef *		gpio_port;
	uint16_t			pin;
	GPIO_PinState		act_on;
	GPIO_PinState		act_off;
	uint32_t			tick_beep;
	uint32_t			tick_alarm;
} task_actuator_cfg_t;

typedef struct
{
	uint32_t			tick;
	task_actuator_st_t	state;
	task_actuator_ev_t	event;
	bool				flag;
} task_actuator_dta_t;

/********************** external data declaration ****************************/
extern task_actuator_dta_t task_actuator_dta_list[];

/********************** external functions declaration ***********************/

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* TASK_ACTUATOR_ATTRIBUTE_H_ */

/********************** end of file ******************************************/
