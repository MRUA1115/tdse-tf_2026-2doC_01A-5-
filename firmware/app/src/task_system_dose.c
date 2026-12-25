/*
 * task_system_dose.c
 *
 * Dosis de agua o de solucion correctora (la usan MANUAL y AUTOMATICO).
 *
 * Con los sensores reales el volumen se mide con el ultrasonido: mientras la
 * valvula esta abierta el nivel del tanque se lee en continuo y la dosis
 * termina cuando la baja del nivel equivale al volumen pedido. Si a los
 * SYS_DOSE_NO_FLOW_MS el nivel no bajo, o si se pasa el tope de tiempo, se
 * cierra la valvula y se marca falla de valvula (el sistema pasa a FALLA).
 *
 * Con la simulacion de sensores (nivel todo/nada) no se puede medir la baja,
 * asi que la dosis se entrega por tiempo: volumen / caudal.
 *
 * Estados: IDLE -> OPEN -> DONE o FAULT. DONE y FAULT quedan hasta que quien
 * pidio la dosis los lee y llama a task_system_dose_clear().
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
#include "sensor_sim.h"
#include "task_sensor_attribute.h"
#include "task_sensor_interface.h"
#include "task_system_attribute.h"
#include "task_system_dose.h"
#include "task_actuator_attribute.h"
#include "task_actuator_interface.h"

/********************** macros and definitions *******************************/
#define DEL_DOSE_MIN		(0ul)

/* 1: dosis medida con el ultrasonido; 0: dosis por tiempo (simulacion) */
#if (1 == SENSOR_SIMULATION_ENABLE)
#define SYS_DOSE_BY_LEVEL	(0)
#else
#define SYS_DOSE_BY_LEVEL	(1)
#endif

/********************** internal data declaration ****************************/

/********************** internal functions declaration ***********************/
static task_sensor_id_t dose_tank(task_actuator_id_t valve);
static int32_t dose_capacity_ml(task_actuator_id_t valve);
static void dose_close(task_system_dose_st_t result);

/********************** internal data definition *****************************/

/********************** external data declaration ****************************/

/********************** external functions definition ************************/
/* Abre la valvula; false si ya hay una dosis o no hay lectura del tanque */
bool task_system_dose_start(task_actuator_id_t valve, int32_t volume_ml)
{
	system_dose_t *p_dose = &task_system_dta.dose;
	task_sensor_id_t tank = dose_tank(valve);
	int32_t flow = (ID_VALVE_WATER == valve) ? SYS_VALVE_WATER_FLOW_ML_S : SYS_VALVE_SOL_FLOW_ML_S;

	if ((ST_SYS_DOSE_OPEN == p_dose->state) || (false == task_system_dta.measures.valid[tank]) ||
		(0l >= volume_ml))
		return false;

	p_dose->valve = valve;
	p_dose->volume_ml = volume_ml;
	p_dose->level_start = task_system_dta.measures.value[tank];
	p_dose->tick = DEL_DOSE_MIN;
	p_dose->tick_max = (uint32_t)((volume_ml * 1000l) / flow);
	p_dose->state = ST_SYS_DOSE_OPEN;

#if (1 == SYS_DOSE_BY_LEVEL)
	(void)put_event_task_sensor_set_continuous(tank, true);
#endif
	put_event_task_actuator(EV_ACT_ON, valve);

	LOGGER_INFO("task_system: dosis %s %ld ml (nivel %ld%%%%)",
				(ID_VALVE_WATER == valve) ? "agua" : "solucion", volume_ml, p_dose->level_start);

	return true;
}

/* Corta la dosis sin resultado (cambio de modo o BACK en MANUAL) */
void task_system_dose_stop(void)
{
	if (ST_SYS_DOSE_OPEN == task_system_dta.dose.state)
		dose_close(ST_SYS_DOSE_IDLE);

	task_system_dta.dose.state = ST_SYS_DOSE_IDLE;
}

void task_system_dose_clear(void)
{
	if (ST_SYS_DOSE_OPEN != task_system_dta.dose.state)
		task_system_dta.dose.state = ST_SYS_DOSE_IDLE;
}

/* Cada 1 ms, despues de procesar las muestras nuevas */
void task_system_dose_update(void)
{
	system_dose_t *p_dose = &task_system_dta.dose;

	if (ST_SYS_DOSE_OPEN != p_dose->state)
		return;

	p_dose->tick++;

#if (1 == SYS_DOSE_BY_LEVEL)
	if (task_system_dose_delivered_ml() >= p_dose->volume_ml)
	{
		dose_close(ST_SYS_DOSE_DONE);
	}
	else if ((SYS_DOSE_NO_FLOW_MS <= p_dose->tick) &&
			 (task_system_dta.measures.value[dose_tank(p_dose->valve)] >= p_dose->level_start))
	{
		LOGGER_INFO("task_system: el nivel no baja, falla de valvula");
		dose_close(ST_SYS_DOSE_FAULT);
	}
	else if ((SYS_DOSE_TIMEOUT_FACTOR * p_dose->tick_max) <= p_dose->tick)
	{
		LOGGER_INFO("task_system: dosis fuera de tiempo, falla de valvula");
		dose_close(ST_SYS_DOSE_FAULT);
	}
#else
	if (p_dose->tick_max <= p_dose->tick)
		dose_close(ST_SYS_DOSE_DONE);
#endif
}

/* Volumen entregado hasta ahora [ml] */
int32_t task_system_dose_delivered_ml(void)
{
	const system_dose_t *p_dose = &task_system_dta.dose;
	int32_t level;

#if (1 == SYS_DOSE_BY_LEVEL)
	level = task_system_dta.measures.value[dose_tank(p_dose->valve)];
	if (level >= p_dose->level_start)
		return 0l;
	return ((p_dose->level_start - level) * dose_capacity_ml(p_dose->valve)) / 100l;
#else
	(void)level;
	if (0ul == p_dose->tick_max)
		return 0l;
	return (int32_t)(((uint32_t)p_dose->volume_ml * p_dose->tick) / p_dose->tick_max);
#endif
}

/* Volumen disponible por encima del nivel minimo del tanque [ml] */
int32_t task_system_dose_available_ml(task_actuator_id_t valve)
{
	const task_system_dta_t *p_dta = &task_system_dta;
	task_sensor_id_t tank = dose_tank(valve);
	int32_t min_pct = p_dta->config.value[(ID_VALVE_WATER == valve) ?
					  ID_PARAM_TANK_WATER_MIN : ID_PARAM_TANK_SOLUTION_MIN];
	int32_t level = p_dta->measures.value[tank];

	if ((false == p_dta->measures.valid[tank]) || (level <= min_pct))
		return 0l;

	return ((level - min_pct) * dose_capacity_ml(valve)) / 100l;
}

/********************** internal functions definition ************************/
static task_sensor_id_t dose_tank(task_actuator_id_t valve)
{
	return (ID_VALVE_WATER == valve) ? ID_SNS_TANK_WATER : ID_SNS_TANK_SOLUTION;
}

static int32_t dose_capacity_ml(task_actuator_id_t valve)
{
	return (ID_VALVE_WATER == valve) ? SYS_TANK_WATER_CAPACITY_ML : SYS_TANK_SOL_CAPACITY_ML;
}

static void dose_close(task_system_dose_st_t result)
{
	system_dose_t *p_dose = &task_system_dta.dose;

	put_event_task_actuator(EV_ACT_OFF, p_dose->valve);
#if (1 == SYS_DOSE_BY_LEVEL)
	(void)put_event_task_sensor_set_continuous(dose_tank(p_dose->valve), false);
#endif

	if (ST_SYS_DOSE_FAULT == result)
		task_system_dta.valve_fault = true;

	if (ST_SYS_DOSE_IDLE != result)
	{
		LOGGER_INFO("task_system: dosis %s, %ld ml en %lu ms",
					(ST_SYS_DOSE_DONE == result) ? "completa" : "con falla",
					task_system_dose_delivered_ml(), p_dose->tick);
	}

	p_dose->state = result;
}

/********************** end of file ******************************************/
