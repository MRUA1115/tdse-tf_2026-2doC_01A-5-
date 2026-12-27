/*
 * task_input.c
 *
 * Antirrebote de las entradas de usuario (mismo statechart que task_sensor del
 * TP3, Actividad 04). Solo lee los pines y avisa a task_system; no decide nada.
 *
 *   NEXT, OK, BACK : avisan al presionar (EV_SYS_NEXT/OK/BACK).
 *   SET_UP         : pulsador enclavado, avisa al enclavar y al liberar.
 *   DIP ON/OFF     : avisa al encender y al apagar.
 *   DIP MAN/AUTO   : avisa al pasar a AUTOMATICO y a MANUAL.
 *
 * Al arrancar, las llaves se inician en el estado contrario al que leen, asi
 * el antirrebote informa su posicion real a task_system a los DEL_BTN_MAX ms.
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
#include "task_system_attribute.h"
#include "task_system_interface.h"
#include "task_input_attribute.h"
#include "task_input.h"

/********************** macros and definitions *******************************/
#define DEL_BTN_MIN		0ul
#define DEL_BTN_MED		25ul
#define DEL_BTN_MAX		50ul

#define INPUT_CFG_QTY		(sizeof(task_input_cfg_list)/sizeof(task_input_cfg_t))
#define INPUT_DTA_QTY		INPUT_CFG_QTY

/********************** internal data declaration ****************************/
const task_input_cfg_t task_input_cfg_list[] = {
	{ID_BTN_NEXT,  BTN_NEXT_PORT,  BTN_NEXT_PIN,  BTN_NEXT_PRESSED,  DEL_BTN_MAX,
	 EV_SYS_IDLE,          EV_SYS_NEXT},
	{ID_BTN_OK,    BTN_OK_PORT,    BTN_OK_PIN,    BTN_OK_PRESSED,    DEL_BTN_MAX,
	 EV_SYS_IDLE,          EV_SYS_OK},
	{ID_BTN_BACK,  BTN_BACK_PORT,  BTN_BACK_PIN,  BTN_BACK_PRESSED,  DEL_BTN_MAX,
	 EV_SYS_IDLE,          EV_SYS_BACK},
	{ID_SW_SETUP,  SW_SETUP_PORT,  SW_SETUP_PIN,  SW_SETUP_PRESSED,  DEL_BTN_MAX,
	 EV_SYS_SETUP_OFF,     EV_SYS_SETUP_ON},
	{ID_DIP_POWER, DIP_POWER_PORT, DIP_POWER_PIN, DIP_POWER_PRESSED, DEL_BTN_MAX,
	 EV_SYS_DIP_POWER_OFF, EV_SYS_DIP_POWER_ON},
	{ID_DIP_MODE,  DIP_MODE_PORT,  DIP_MODE_PIN,  DIP_MODE_PRESSED,  DEL_BTN_MAX,
	 EV_SYS_DIP_MANUAL,    EV_SYS_DIP_AUTO}
};

task_input_dta_t task_input_dta_list[INPUT_DTA_QTY];

/********************** internal functions declaration ***********************/
void task_input_statechart(uint32_t index);

/********************** internal data definition *****************************/
const char *p_task_input 		= "Task Input (Input Statechart)";
const char *p_task_input_ 		= "Non-Blocking Code";
const char *p_task_input__ 		= "(Update by Time Code, period = 1mS)";

/********************** external data declaration ****************************/

/********************** external functions definition ************************/
void task_input_init(void *parameters)
{
	uint32_t index;
	const task_input_cfg_t *p_task_input_cfg;
	task_input_dta_t *p_task_input_dta;
	task_input_st_t state;
	task_input_ev_t event;

	/* Print out: Task Initialized */
	LOGGER_INFO(" ");
	LOGGER_INFO("  %s is running - Tick [mS] = %lu", GET_NAME(task_input_init), HAL_GetTick());
	LOGGER_INFO("   %s is a %s", GET_NAME(task_input), p_task_input);
	LOGGER_INFO("   %s is a %s", GET_NAME(task_input), p_task_input_);
	LOGGER_INFO("   %s is a %s", GET_NAME(task_input), p_task_input__);

	for (index = 0; INPUT_DTA_QTY > index; index++)
	{
		/* Update Task Input Configuration & Data Pointer */
		p_task_input_cfg = &task_input_cfg_list[index];
		p_task_input_dta = &task_input_dta_list[index];

		/* Init & Print out: Index & Task execution FSM */
		state = ST_BTN_UP;
		event = EV_BTN_UP;

		/* Llave abierta al arrancar: se parte de DOWN para que avise signal_up */
		if ((EV_SYS_IDLE != p_task_input_cfg->signal_up) &&
			(p_task_input_cfg->pressed != HAL_GPIO_ReadPin(p_task_input_cfg->gpio_port, p_task_input_cfg->pin)))
		{
			state = ST_BTN_DOWN;
			event = EV_BTN_DOWN;
		}

		p_task_input_dta->tick = DEL_BTN_MIN;
		p_task_input_dta->state = state;
		p_task_input_dta->event = event;

		LOGGER_INFO(" ");
		LOGGER_INFO("   %s = %lu   %s = %lu   %s = %lu",
					GET_NAME(index), index,
					GET_NAME(state), (uint32_t)state,
					GET_NAME(event), (uint32_t)event);
	}
}

void task_input_update(void *parameters)
{
	uint32_t index;

	for (index = 0; INPUT_DTA_QTY > index; index++)
	{
		/* Run Task Statechart */
		task_input_statechart(index);
	}
}

void task_input_statechart(uint32_t index)
{
	const task_input_cfg_t *p_task_input_cfg;
	task_input_dta_t *p_task_input_dta;

	/* Update Task Input Configuration & Data Pointer */
	p_task_input_cfg = &task_input_cfg_list[index];
	p_task_input_dta = &task_input_dta_list[index];

	if (p_task_input_cfg->pressed == HAL_GPIO_ReadPin(p_task_input_cfg->gpio_port, p_task_input_cfg->pin))
	{
		p_task_input_dta->event = EV_BTN_DOWN;
	}
	else
	{
		p_task_input_dta->event = EV_BTN_UP;
	}

	switch (p_task_input_dta->state)
	{
		case ST_BTN_UP:

			if (EV_BTN_DOWN == p_task_input_dta->event)
			{
				p_task_input_dta->tick = p_task_input_cfg->tick_max;
				p_task_input_dta->state = ST_BTN_FALLING;
			}

			break;

		case ST_BTN_FALLING:

			p_task_input_dta->tick--;
			if (DEL_BTN_MIN == p_task_input_dta->tick)
			{
				if (EV_BTN_DOWN == p_task_input_dta->event)
				{
					if (EV_SYS_IDLE != p_task_input_cfg->signal_down)
						(void)put_event_task_system(p_task_input_cfg->signal_down);
					p_task_input_dta->state = ST_BTN_DOWN;
				}
				else
				{
					p_task_input_dta->state = ST_BTN_UP;
				}
			}

			break;

		case ST_BTN_DOWN:

			if (EV_BTN_UP == p_task_input_dta->event)
			{
				p_task_input_dta->tick = p_task_input_cfg->tick_max;
				p_task_input_dta->state = ST_BTN_RISING;
			}

			break;

		case ST_BTN_RISING:

			p_task_input_dta->tick--;
			if (DEL_BTN_MIN == p_task_input_dta->tick)
			{
				if (EV_BTN_UP == p_task_input_dta->event)
				{
					if (EV_SYS_IDLE != p_task_input_cfg->signal_up)
						(void)put_event_task_system(p_task_input_cfg->signal_up);
					p_task_input_dta->state = ST_BTN_UP;
				}
				else
				{
					p_task_input_dta->state = ST_BTN_DOWN;
				}
			}

			break;

		default:

			p_task_input_dta->tick  = DEL_BTN_MIN;
			p_task_input_dta->state = ST_BTN_UP;
			p_task_input_dta->event = EV_BTN_UP;

			break;
	}
}

/********************** end of file ******************************************/
