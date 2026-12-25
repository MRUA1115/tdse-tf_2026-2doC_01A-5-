/*
 * task_actuator_interface.c
 *
 * Igual que en el TP3: cada actuador guarda el ultimo evento recibido.
 */

/********************** inclusions *******************************************/
/* Project includes */
#include "main.h"

/* Demo includes */
#include "logger.h"
#include "dwt.h"

/* Application & Tasks includes */
#include "board.h"
#include "app.h"
#include "task_actuator_attribute.h"
#include "task_actuator_interface.h"

/********************** external functions definition ************************/
void put_event_task_actuator(task_actuator_ev_t event, task_actuator_id_t identifier)
{
	task_actuator_dta_t *p_task_actuator_dta;

	if (ID_ACT_QTY <= identifier)
		return;

	p_task_actuator_dta = &task_actuator_dta_list[identifier];

	p_task_actuator_dta->event = event;
	p_task_actuator_dta->flag = true;
}

/* Encendido fijo (ST_ACT_ON); el pitido y la alarma no cuentan */
bool is_on_task_actuator(task_actuator_id_t identifier)
{
	if (ID_ACT_QTY <= identifier)
		return false;

	return (ST_ACT_ON == task_actuator_dta_list[identifier].state);
}

/********************** end of file ******************************************/
