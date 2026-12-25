/*
 * task_actuator.c
 *
 * Actuadores on/off por GPIO (mismo esquema que task_actuator del TP3,
 * Actividad 04). Por ahora se prueban con LEDs.
 *
 * El buzzer se supone ACTIVO (suena con el pin en alto), asi que el pitido de
 * tecla y la alarma intermitente se hacen solo prendiendo y apagando el pin.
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
#include "task_actuator.h"

/********************** macros and definitions *******************************/
#define DEL_ACT_MIN		0ul
#define DEL_ACT_BEEP	50ul	/* pitido de tecla [ms] */
#define DEL_ACT_ALARM	200ul	/* alarma: 200 ms encendido / 200 ms apagado */

#define ACTUATOR_CFG_QTY	(sizeof(task_actuator_cfg_list)/sizeof(task_actuator_cfg_t))
#define ACTUATOR_DTA_QTY	ACTUATOR_CFG_QTY

/********************** internal data declaration ****************************/
const task_actuator_cfg_t task_actuator_cfg_list[] = {
	{ID_VALVE_WATER,    VALVE_WATER_PORT,    VALVE_WATER_PIN,    VALVE_WATER_ON,    VALVE_WATER_OFF,
	 DEL_ACT_BEEP, DEL_ACT_ALARM},
	{ID_VALVE_SOLUTION, VALVE_SOLUTION_PORT, VALVE_SOLUTION_PIN, VALVE_SOLUTION_ON, VALVE_SOLUTION_OFF,
	 DEL_ACT_BEEP, DEL_ACT_ALARM},
	{ID_FAN,            FAN_PORT,            FAN_PIN,            FAN_ON,            FAN_OFF,
	 DEL_ACT_BEEP, DEL_ACT_ALARM},
	{ID_LAMP,           LAMP_PORT,           LAMP_PIN,           LAMP_ON,           LAMP_OFF,
	 DEL_ACT_BEEP, DEL_ACT_ALARM},
	{ID_BUZZER,         BUZZER_PORT,         BUZZER_PIN,         BUZZER_ON,         BUZZER_OFF,
	 DEL_ACT_BEEP, DEL_ACT_ALARM}
};

task_actuator_dta_t task_actuator_dta_list[ACTUATOR_DTA_QTY];

/********************** internal functions declaration ***********************/
void task_actuator_statechart(uint32_t index);

/********************** internal data definition *****************************/
const char *p_task_actuator 		= "Task Actuator (Actuator Statechart)";
const char *p_task_actuator_ 		= "Non-Blocking Code";
const char *p_task_actuator__ 		= "(Update by Time Code, period = 1mS)";

/********************** external data declaration ****************************/

/********************** external functions definition ************************/
void task_actuator_init(void *parameters)
{
	uint32_t index;
	const task_actuator_cfg_t *p_task_actuator_cfg;
	task_actuator_dta_t *p_task_actuator_dta;
	task_actuator_st_t state;
	task_actuator_ev_t event;
	bool b_event;

	/* Print out: Task Initialized */
	LOGGER_INFO(" ");
	LOGGER_INFO("  %s is running - Tick [mS] = %lu", GET_NAME(task_actuator_init), HAL_GetTick());
	LOGGER_INFO("   %s is a %s", GET_NAME(task_actuator), p_task_actuator);
	LOGGER_INFO("   %s is a %s", GET_NAME(task_actuator), p_task_actuator_);
	LOGGER_INFO("   %s is a %s", GET_NAME(task_actuator), p_task_actuator__);

	for (index = 0; ACTUATOR_DTA_QTY > index; index++)
	{
		/* Update Task Actuator Configuration & Data Pointer */
		p_task_actuator_cfg = &task_actuator_cfg_list[index];
		p_task_actuator_dta = &task_actuator_dta_list[index];

		/* Init & Print out: Index & Task execution FSM */
		state = ST_ACT_OFF;
		p_task_actuator_dta->state = state;

		event = EV_ACT_OFF;
		p_task_actuator_dta->event = event;

		b_event = false;
		p_task_actuator_dta->flag = b_event;

		p_task_actuator_dta->tick = DEL_ACT_MIN;

		LOGGER_INFO(" ");
		LOGGER_INFO("   %s = %lu   %s = %lu   %s = %lu   %s = %s",
					 GET_NAME(index), index,
					 GET_NAME(state), (uint32_t)state,
					 GET_NAME(event), (uint32_t)event,
					 GET_NAME(b_event), (b_event ? "true" : "false"));

		HAL_GPIO_WritePin(p_task_actuator_cfg->gpio_port, p_task_actuator_cfg->pin, p_task_actuator_cfg->act_off);
	}
}

void task_actuator_update(void *parameters)
{
	uint32_t index;

	for (index = 0; ACTUATOR_DTA_QTY > index; index++)
	{
		/* Run Task Statechart */
		task_actuator_statechart(index);
	}
}

void task_actuator_statechart(uint32_t index)
{
	const task_actuator_cfg_t *p_task_actuator_cfg;
	task_actuator_dta_t *p_task_actuator_dta;
	task_actuator_ev_t event = EV_ACT_OFF;
	bool b_event = false;

	/* Update Task Actuator Configuration & Data Pointer */
	p_task_actuator_cfg = &task_actuator_cfg_list[index];
	p_task_actuator_dta = &task_actuator_dta_list[index];

	/* Escrutar: se consume el evento pendiente */
	if (true == p_task_actuator_dta->flag)
	{
		p_task_actuator_dta->flag = false;
		event = p_task_actuator_dta->event;
		b_event = true;
	}

	/* Eventos que valen desde cualquier estado: apagar, encender y alarma */
	if (true == b_event)
	{
		if ((EV_ACT_OFF == event) && (ST_ACT_OFF != p_task_actuator_dta->state))
		{
			HAL_GPIO_WritePin(p_task_actuator_cfg->gpio_port, p_task_actuator_cfg->pin, p_task_actuator_cfg->act_off);
			p_task_actuator_dta->state = ST_ACT_OFF;
			return;
		}

		if ((EV_ACT_ON == event) && (ST_ACT_ON != p_task_actuator_dta->state))
		{
			HAL_GPIO_WritePin(p_task_actuator_cfg->gpio_port, p_task_actuator_cfg->pin, p_task_actuator_cfg->act_on);
			p_task_actuator_dta->state = ST_ACT_ON;
			return;
		}

		if ((EV_ACT_ALARM == event) &&
			(ST_ACT_ALARM_ON != p_task_actuator_dta->state) &&
			(ST_ACT_ALARM_OFF != p_task_actuator_dta->state))
		{
			HAL_GPIO_WritePin(p_task_actuator_cfg->gpio_port, p_task_actuator_cfg->pin, p_task_actuator_cfg->act_on);
			p_task_actuator_dta->tick = p_task_actuator_cfg->tick_alarm;
			p_task_actuator_dta->state = ST_ACT_ALARM_ON;
			return;
		}
	}

	switch (p_task_actuator_dta->state)
	{
		case ST_ACT_OFF:

			/* El pitido solo arranca desde apagado: no tapa la alarma */
			if ((true == b_event) && (EV_ACT_BEEP == event))
			{
				HAL_GPIO_WritePin(p_task_actuator_cfg->gpio_port, p_task_actuator_cfg->pin, p_task_actuator_cfg->act_on);
				p_task_actuator_dta->tick = p_task_actuator_cfg->tick_beep;
				p_task_actuator_dta->state = ST_ACT_BEEP;
			}

			break;

		case ST_ACT_ON:

			break;

		case ST_ACT_BEEP:

			p_task_actuator_dta->tick--;
			if (DEL_ACT_MIN == p_task_actuator_dta->tick)
			{
				HAL_GPIO_WritePin(p_task_actuator_cfg->gpio_port, p_task_actuator_cfg->pin, p_task_actuator_cfg->act_off);
				p_task_actuator_dta->state = ST_ACT_OFF;
			}

			break;

		case ST_ACT_ALARM_ON:

			p_task_actuator_dta->tick--;
			if (DEL_ACT_MIN == p_task_actuator_dta->tick)
			{
				HAL_GPIO_WritePin(p_task_actuator_cfg->gpio_port, p_task_actuator_cfg->pin, p_task_actuator_cfg->act_off);
				p_task_actuator_dta->tick = p_task_actuator_cfg->tick_alarm;
				p_task_actuator_dta->state = ST_ACT_ALARM_OFF;
			}

			break;

		case ST_ACT_ALARM_OFF:

			p_task_actuator_dta->tick--;
			if (DEL_ACT_MIN == p_task_actuator_dta->tick)
			{
				HAL_GPIO_WritePin(p_task_actuator_cfg->gpio_port, p_task_actuator_cfg->pin, p_task_actuator_cfg->act_on);
				p_task_actuator_dta->tick = p_task_actuator_cfg->tick_alarm;
				p_task_actuator_dta->state = ST_ACT_ALARM_ON;
			}

			break;

		default:

			HAL_GPIO_WritePin(p_task_actuator_cfg->gpio_port, p_task_actuator_cfg->pin, p_task_actuator_cfg->act_off);
			p_task_actuator_dta->tick  = DEL_ACT_MIN;
			p_task_actuator_dta->state = ST_ACT_OFF;
			p_task_actuator_dta->event = EV_ACT_OFF;
			p_task_actuator_dta->flag = false;

			break;
	}
}

/********************** end of file ******************************************/
