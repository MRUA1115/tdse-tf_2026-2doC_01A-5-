/*
 * task_system_auto.c
 *
 * Modo AUTOMATICO (Propuesta, casos de uso 1 a 3), con los umbrales de SET_UP:
 *
 *   Ventilador: se enciende si la temperatura supera la maxima y se apaga al
 *               bajar SYS_FAN_HYST_X10 por debajo.
 *   Lampara:    se enciende si la luz baja de la minima y se apaga al subir
 *               SYS_LAMP_HYST_PCT por encima.
 *   Riego:      si la humedad baja de la minima entrega la dosis de agua, espera
 *               SYS_AUTO_SOAK_MS a que el agua se absorba y pide una medicion
 *               nueva; no vuelve a regar con la misma muestra.
 *   pH:         si supera el maximo entrega la dosis de solucion, espera la
 *               mezcla (SYS_PH_MIX_MS), vuelve a medir y repite hasta volver al
 *               rango o hasta SYS_PH_DOSE_MAX dosis; ahi suena la alarma.
 *               Una lectura fuera del rango fisico es falla de sensor y no se
 *               dosifica.
 *
 * Se riega o se dosifica de a una valvula por vez. Si el tanque queda bajo el
 * minimo o la valvula falla, task_system pasa a FALLA.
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
#include "task_sensor_attribute.h"
#include "task_sensor_interface.h"
#include "task_system_attribute.h"
#include "task_system_auto.h"
#include "task_system_dose.h"
#include "task_actuator_attribute.h"
#include "task_actuator_interface.h"

/********************** macros and definitions *******************************/
#define DEL_AUTO_MIN		(0ul)

/********************** internal data declaration ****************************/

/********************** internal functions declaration ***********************/
static void auto_climate(void);
static bool auto_need_water(void);
static bool auto_need_solution(void);
static void auto_set_ph_alarm(bool active);

/********************** internal data definition *****************************/

/********************** external data declaration ****************************/

/********************** external functions definition ************************/
/* Al entrar a AUTOMATICO: control en reposo y mediciones nuevas */
void task_system_auto_reset(void)
{
	system_auto_t *p_auto = &task_system_dta.control;

	p_auto->state = ST_SYS_AUTO_IDLE;
	p_auto->tick = DEL_AUTO_MIN;
	p_auto->dose_count = 0ul;
	p_auto->humidity_count = task_system_dta.measure_count[ID_SNS_HUMIDITY] - 1ul;
	p_auto->ph_count = task_system_dta.measure_count[ID_SNS_PH];
	p_auto->ph_alarm = false;
	p_auto->ph_sensor_fault = false;
}

/* Cada 1 ms en AUTOMATICO, despues de task_system_dose_update() */
void task_system_auto_update(void)
{
	task_system_dta_t *p_dta = &task_system_dta;
	system_auto_t *p_auto = &p_dta->control;

	auto_climate();

	switch (p_auto->state)
	{
		case ST_SYS_AUTO_IDLE:

			if (true == auto_need_water())
			{
				p_auto->humidity_count = p_dta->measure_count[ID_SNS_HUMIDITY];
				if (true == task_system_dose_start(ID_VALVE_WATER, p_dta->config.value[ID_PARAM_DOSE_WATER]))
					p_auto->state = ST_SYS_AUTO_WATERING;
			}
			else if (true == auto_need_solution())
			{
				p_auto->dose_count = 0ul;
				if (true == task_system_dose_start(ID_VALVE_SOLUTION, p_dta->config.value[ID_PARAM_DOSE_SOLUTION]))
				{
					p_auto->dose_count = 1ul;
					p_auto->state = ST_SYS_AUTO_DOSING;
				}
			}

			break;

		case ST_SYS_AUTO_WATERING:

			if (ST_SYS_DOSE_OPEN != p_dta->dose.state)
			{
				/* DONE: esperar absorcion. FAULT: task_system pasa a FALLA */
				task_system_dose_clear();
				p_auto->tick = SYS_AUTO_SOAK_MS;
				p_auto->state = ST_SYS_AUTO_SOAKING;
			}

			break;

		case ST_SYS_AUTO_SOAKING:

			p_auto->tick--;
			if (DEL_AUTO_MIN == p_auto->tick)
			{
				(void)put_event_task_sensor_scan(ID_SNS_HUMIDITY);
				p_auto->state = ST_SYS_AUTO_IDLE;
			}

			break;

		case ST_SYS_AUTO_DOSING:

			if (ST_SYS_DOSE_OPEN != p_dta->dose.state)
			{
				task_system_dose_clear();
				p_auto->tick = SYS_PH_MIX_MS;
				p_auto->state = ST_SYS_AUTO_MIXING;
			}

			break;

		case ST_SYS_AUTO_MIXING:

			p_auto->tick--;
			if (DEL_AUTO_MIN == p_auto->tick)
			{
				p_auto->ph_count = p_dta->measure_count[ID_SNS_PH];
				(void)put_event_task_sensor_scan(ID_SNS_PH);
				p_auto->state = ST_SYS_AUTO_WAIT_PH;
			}

			break;

		case ST_SYS_AUTO_WAIT_PH:

			/* Esperar una muestra de pH posterior a la mezcla */
			if (p_auto->ph_count != p_dta->measure_count[ID_SNS_PH])
			{
				if (false == auto_need_solution())
				{
					LOGGER_INFO("task_system: pH corregido con %lu dosis", p_auto->dose_count);
					p_auto->dose_count = 0ul;
					p_auto->state = ST_SYS_AUTO_IDLE;
				}
				else if (SYS_PH_DOSE_MAX <= p_auto->dose_count)
				{
					LOGGER_INFO("task_system: limite de dosis de pH alcanzado");
					auto_set_ph_alarm(true);
					p_auto->state = ST_SYS_AUTO_IDLE;
				}
				else if (true == task_system_dose_start(ID_VALVE_SOLUTION,
														p_dta->config.value[ID_PARAM_DOSE_SOLUTION]))
				{
					p_auto->dose_count++;
					p_auto->state = ST_SYS_AUTO_DOSING;
				}
				else
				{
					p_auto->state = ST_SYS_AUTO_IDLE;
				}
			}

			break;

		default:

			task_system_auto_reset();

			break;
	}

	/* La alarma de pH se corta cuando una lectura vuelve al rango */
	if ((true == p_auto->ph_alarm) && (true == p_dta->measures.valid[ID_SNS_PH]) &&
		(p_dta->measures.value[ID_SNS_PH] <= p_dta->config.value[ID_PARAM_PH_MAX]))
	{
		auto_set_ph_alarm(false);
	}
}

/* Texto de estado para el LCD (NULL si no hay nada que avisar) */
const char *task_system_auto_status(void)
{
	const system_auto_t *p_auto = &task_system_dta.control;

	if (true == p_auto->ph_alarm)
		return "Limite dosis pH";
	if (true == p_auto->ph_sensor_fault)
		return "Falla sensor pH";

	switch (p_auto->state)
	{
		case ST_SYS_AUTO_WATERING:	return "Regando...";
		case ST_SYS_AUTO_SOAKING:	return "Absorbiendo...";
		case ST_SYS_AUTO_DOSING:	return "Corrigiendo pH";
		case ST_SYS_AUTO_MIXING:
		case ST_SYS_AUTO_WAIT_PH:	return "Mezclando...";
		default:					return NULL;
	}
}

/********************** internal functions definition ************************/
/* Ventilador y lampara por umbral con histeresis */
static void auto_climate(void)
{
	const task_system_dta_t *p_dta = &task_system_dta;
	const system_measures_t *p_m = &p_dta->measures;
	bool fan_on = is_on_task_actuator(ID_FAN);
	bool lamp_on = is_on_task_actuator(ID_LAMP);
	int32_t t_max = p_dta->config.value[ID_PARAM_TEMPERATURE_MAX];
	int32_t l_min = p_dta->config.value[ID_PARAM_LIGHT_MIN];

	if (true == p_m->valid[ID_SNS_TEMPERATURE])
	{
		if ((false == fan_on) && (p_m->value[ID_SNS_TEMPERATURE] > t_max))
		{
			put_event_task_actuator(EV_ACT_ON, ID_FAN);
			LOGGER_INFO("task_system: ventilador ON");
		}
		else if ((true == fan_on) && (p_m->value[ID_SNS_TEMPERATURE] < (t_max - SYS_FAN_HYST_X10)))
		{
			put_event_task_actuator(EV_ACT_OFF, ID_FAN);
			LOGGER_INFO("task_system: ventilador OFF");
		}
	}

	if (true == p_m->valid[ID_SNS_LIGHT])
	{
		if ((false == lamp_on) && (p_m->value[ID_SNS_LIGHT] < l_min))
		{
			put_event_task_actuator(EV_ACT_ON, ID_LAMP);
			LOGGER_INFO("task_system: lampara ON");
		}
		else if ((true == lamp_on) && (p_m->value[ID_SNS_LIGHT] > (l_min + SYS_LAMP_HYST_PCT)))
		{
			put_event_task_actuator(EV_ACT_OFF, ID_LAMP);
			LOGGER_INFO("task_system: lampara OFF");
		}
	}
}

/* Humedad baja con una muestra que todavia no se uso para regar */
static bool auto_need_water(void)
{
	const task_system_dta_t *p_dta = &task_system_dta;

	return ((true == p_dta->measures.valid[ID_SNS_HUMIDITY]) &&
			(p_dta->control.humidity_count != p_dta->measure_count[ID_SNS_HUMIDITY]) &&
			(p_dta->measures.value[ID_SNS_HUMIDITY] < p_dta->config.value[ID_PARAM_HUMIDITY_MIN]));
}

/* pH sobre el maximo; fuera del rango fisico es falla de sensor */
static bool auto_need_solution(void)
{
	task_system_dta_t *p_dta = &task_system_dta;
	int32_t ph = p_dta->measures.value[ID_SNS_PH];

	if (false == p_dta->measures.valid[ID_SNS_PH])
		return false;

	if ((SYS_PH_VALID_MIN > ph) || (SYS_PH_VALID_MAX < ph))
	{
		if (false == p_dta->control.ph_sensor_fault)
		{
			LOGGER_INFO("task_system: lectura de pH fuera de rango, falla de sensor");
		}
		p_dta->control.ph_sensor_fault = true;
		return false;
	}

	p_dta->control.ph_sensor_fault = false;

	return ((false == p_dta->control.ph_alarm) &&
			(ph > p_dta->config.value[ID_PARAM_PH_MAX]));
}

static void auto_set_ph_alarm(bool active)
{
	task_system_dta.control.ph_alarm = active;
	put_event_task_actuator((true == active) ? EV_ACT_ALARM : EV_ACT_OFF, ID_BUZZER);
}

/********************** end of file ******************************************/
