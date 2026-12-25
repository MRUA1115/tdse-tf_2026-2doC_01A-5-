/*
 * task_system.c
 *
 * Task System (version minima para integrar sensores y comunicacion).
 *
 * Responsabilidades:
 *  - Convertir las muestras crudas de task_sensor a unidades fisicas
 *    (task_sensor solo adquiere; la conversion es del sistema).
 *  - Detectar tanque bajo nivel minimo (con histeresis).
 *  - Decidir el modo de operacion por prioridad (Propuesta, Tabla 2):
 *      APAGADO > SET_UP > FALLA > MANUAL / AUTOMATICO
 *  - Publicar el estado y los avisos a task_comm (que arma las tramas BLE).
 *
 * Pendiente: control de actuadores, menus del LCD y la tarea de DIPs/botones
 * que generara los eventos EV_SYS_DIP_xxx / EV_SYS_SETUP_xxx.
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
#include "task_system_interface.h"
#include "task_comm_attribute.h"
#include "task_comm_interface.h"
#include "task_actuator_attribute.h"
#include "task_actuator_interface.h"
#include "task_system_menu.h"
#include "task_system_dose.h"
#include "task_system_auto.h"
#include "config_flash.h"

/********************** macros and definitions *******************************/
#define DEL_SYS_MIN			(0ul)

/********************** internal data declaration ****************************/
task_system_dta_t task_system_dta;

/********************** internal functions declaration ***********************/
void task_system_statechart(void);
static void task_system_process_event(task_system_ev_t event);
static bool task_system_process_sensors(void);
static int32_t task_system_convert(task_sensor_id_t sensor, uint16_t raw);
static bool task_system_update_tank(bool was_low, const system_measures_t *p_measures,
									task_sensor_id_t sensor);
static task_system_st_t task_system_next_state(void);
static void task_system_enter_state(task_system_st_t state);
static void task_system_exit_state(task_system_st_t state);

/********************** internal data definition *****************************/
const char *p_task_system 		= "Task System (System Statechart)";
const char *p_task_system_ 		= "Non-Blocking Code";
const char *p_task_system__ 	= "(Update by Time Code, period = 1mS)";

static const char *p_state_name[ST_SYS_QTY] =
{
	"APAGADO", "SET_UP", "FALLA", "MANUAL", "AUTOMATICO"
};

static const char *p_event_name[] =
{
	"IDLE", "DIP_ON", "DIP_OFF", "DIP_AUTO", "DIP_MANUAL",
	"SET_UP_ON", "SET_UP_OFF", "NEXT", "OK", "BACK"
};

/* Calibracion lineal de los canales analogicos (ADC 12 bits).
 * PROVISORIA: el pH se simula con un potenciometro (0..3,3 V -> pH 0..14) y
 * el LDR va en divisor con 10 kOhm a GND (mas luz -> mas tension). */
static const sensor_calibration_t sensor_calibration_ph    = { 0u, 4095u, 0l, 1400l };	/* [0,01] */
static const sensor_calibration_t sensor_calibration_light = { 0u, 4095u, 0l,  100l };	/* [%]    */

/********************** external data declaration ****************************/

/********************** external functions definition ************************/
void task_system_init(void *parameters)
{
	task_system_dta_t 	*p_task_system_dta;
	task_system_st_t	state;
	task_system_ev_t	event;
	bool b_event;
	uint32_t i;

	/* Print out: Task Initialized */
	LOGGER_INFO(" ");
	LOGGER_INFO("  %s is running - Tick [mS] = %lu", GET_NAME(task_system_init), HAL_GetTick());
	LOGGER_INFO("   %s is a %s", GET_NAME(task_system), p_task_system);
	LOGGER_INFO("   %s is a %s", GET_NAME(task_system), p_task_system_);
	LOGGER_INFO("   %s is a %s", GET_NAME(task_system), p_task_system__);

	init_event_task_system();

	/* Update Task System Data Pointer */
	p_task_system_dta = &task_system_dta;

	/* Arranca APAGADO: task_input informa la posicion real de los DIPs y del
	 * pulsador SET_UP a los pocos ms (antirrebote) */
	p_task_system_dta->inputs.power_on = false;
	p_task_system_dta->inputs.auto_mode = false;
	p_task_system_dta->inputs.setup_latched = false;

	for (i = 0; i < (uint32_t)ID_SNS_QTY; i++)
	{
		p_task_system_dta->measures.value[i] = 0l;
		p_task_system_dta->measures.valid[i] = false;
	}
	p_task_system_dta->tank_water_low = false;
	p_task_system_dta->tank_solution_low = false;
	p_task_system_dta->tick = DEL_SYS_MIN;

	/* Configuracion guardada en Flash; si no hay una valida, la por defecto */
	if ((true == config_flash_load(&p_task_system_dta->config, sizeof(p_task_system_dta->config))) &&
		(true == task_system_config_check(&p_task_system_dta->config)))
	{
		LOGGER_INFO("   configuracion leida de Flash (CRC ok)");
	}
	else
	{
		task_system_config_default(&p_task_system_dta->config);
		LOGGER_INFO("   configuracion por defecto (sin datos validos en Flash)");
	}
	p_task_system_dta->config_changed = false;
	task_system_menu_reset();

	p_task_system_dta->valve_fault = false;
	for (i = 0; i < (uint32_t)ID_SNS_QTY; i++)
		p_task_system_dta->measure_count[i] = 0ul;
	p_task_system_dta->dose.state = ST_SYS_DOSE_IDLE;
	task_system_auto_reset();

	/* Init & Print out: Task execution FSM */
	state = task_system_next_state();
	p_task_system_dta->state = state;

	event = EV_SYS_IDLE;
	p_task_system_dta->event = event;

	b_event = false;
	p_task_system_dta->flag = b_event;

	LOGGER_INFO("   %s = %lu   %s = %lu   %s = %s",
				GET_NAME(state), (uint32_t)state,
				GET_NAME(event), (uint32_t)event,
				GET_NAME(b_event), (b_event ? "true" : "false"));

	/* Primer estado para el telefono (todavia sin mediciones) */
	put_status_task_comm(p_task_system_dta->state, &p_task_system_dta->measures);
}

void task_system_update(void *parameters)
{
	/* Run Task Statechart */
	task_system_statechart();
}

void task_system_statechart(void)
{
	task_system_dta_t *p_task_system_dta;
	task_system_st_t next_state;
	bool b_publish = false;

	/* Update Task System Data Pointer */
	p_task_system_dta = &task_system_dta;

	/* Escrutar: un evento de usuario por vuelta */
	if (true == any_event_task_system())
	{
		p_task_system_dta->event = get_event_task_system();
		p_task_system_dta->flag = true;
	}

	if (true == p_task_system_dta->flag)
	{
		p_task_system_dta->flag = false;
		task_system_process_event(p_task_system_dta->event);
	}

	/* Escrutar: muestras nuevas de task_sensor */
	if (true == task_system_process_sensors())
		b_publish = true;

	/* Dosis en curso (MANUAL o AUTOMATICO); una falla de valvula lleva a FALLA */
	task_system_dose_update();

	/* Procesar: modo resultante por prioridad */
	next_state = task_system_next_state();

	/* Actuar: acciones por estado */
	switch (p_task_system_dta->state)
	{
		case ST_SYS_OFF:
		case ST_SYS_SETUP:
		case ST_SYS_FAULT:
			/* Actuadores apagados (task_system_enter_state). El menu de SET_UP
			 * y la alarma de FALLA se atienden en task_system_menu */
			break;

		case ST_SYS_MANUAL:
			/* Menu de accionamiento manual en task_system_menu */
			break;

		case ST_SYS_AUTO:
			/* Control por umbrales configurados en SET_UP */
			task_system_auto_update();
			break;

		default:
			next_state = ST_SYS_OFF;
			break;
	}

	/* Transicion de modo */
	if (next_state != p_task_system_dta->state)
	{
		LOGGER_INFO("task_system: %s -> %s",
					p_state_name[p_task_system_dta->state], p_state_name[next_state]);
		task_system_exit_state(p_task_system_dta->state);
		p_task_system_dta->state = next_state;
		task_system_enter_state(next_state);
		b_publish = true;
	}

	/* Menus, dosis manual y LCD */
	task_system_menu_update();

	if (true == b_publish)
		put_status_task_comm(p_task_system_dta->state, &p_task_system_dta->measures);
}

/********************** internal functions definition ************************/
static void task_system_process_event(task_system_ev_t event)
{
	system_inputs_t *p_inputs = &task_system_dta.inputs;

	switch (event)
	{
		case EV_SYS_DIP_POWER_ON:	p_inputs->power_on = true;		break;
		case EV_SYS_DIP_POWER_OFF:
			/* Apagar es la forma de reconocer una falla de valvula */
			p_inputs->power_on = false;
			task_system_dta.valve_fault = false;
			break;
		case EV_SYS_DIP_AUTO:		p_inputs->auto_mode = true;		break;
		case EV_SYS_DIP_MANUAL:		p_inputs->auto_mode = false;	break;
		case EV_SYS_SETUP_ON:		p_inputs->setup_latched = true;	break;
		case EV_SYS_SETUP_OFF:		p_inputs->setup_latched = false;	break;

		case EV_SYS_NEXT:
		case EV_SYS_OK:
		case EV_SYS_BACK:
			/* Requisito 4.2: los botones solo actuan en MANUAL y SET_UP.
			 * Pitido corto para confirmar que la tecla se tomo. */
			if ((ST_SYS_MANUAL == task_system_dta.state) || (ST_SYS_SETUP == task_system_dta.state))
			{
				put_event_task_actuator(EV_ACT_BEEP, ID_BUZZER);
				task_system_menu_event(event);
			}
			break;

		default:
			break;
	}

	if (EV_SYS_IDLE != event)
	{
		LOGGER_INFO("task_system: evento %s", p_event_name[event]);
	}
}

/* Acciones de entrada a cada modo: se parte siempre con los actuadores
 * apagados y el menu en la pantalla principal */
static void task_system_enter_state(task_system_st_t state)
{
	uint32_t id;

	task_system_dose_stop();

	for (id = 0; id < (uint32_t)ID_ACT_QTY; id++)
		put_event_task_actuator(EV_ACT_OFF, (task_actuator_id_t)id);

	task_system_menu_reset();

	/* AUTOMATICO arranca con el control en reposo y mediciones nuevas */
	if (ST_SYS_AUTO == state)
	{
		task_system_auto_reset();
		put_event_task_sensor_scan_all();
	}

	/* Alarma unica del buzzer solo en FALLA */
	if (ST_SYS_FAULT == state)
		put_event_task_actuator(EV_ACT_ALARM, ID_BUZZER);
}

/* Acciones de salida de cada modo */
static void task_system_exit_state(task_system_st_t state)
{
	/* Requisito 5.2: se guarda solo al salir de SET_UP y si se confirmo algo */
	uint32_t time_us = 0ul;

	if ((ST_SYS_SETUP == state) && (true == task_system_dta.config_changed))
	{
		/* Excepcion del WCET: borrar y grabar la pagina bloquea la CPU */
		if (true == config_flash_save(&task_system_dta.config, sizeof(task_system_dta.config), &time_us))
		{
			LOGGER_INFO("task_system: configuracion guardada en Flash (%lu us)", time_us);
		}
		else
		{
			LOGGER_INFO("task_system: error al guardar la configuracion en Flash");
		}
		task_system_dta.config_changed = false;
	}
}

/* Lee las muestras de task_sensor, convierte las nuevas y actualiza el estado
 * de los tanques. Devuelve true si hubo datos nuevos.
 * Las muestras nuevas se detectan por sample_count en lugar de consumir los
 * eventos de task_sensor: asi otros consumidores (system.c, la prueba del
 * potenciometro de pH) pueden usar EV_xxx_SCANNED sin conflicto. */
static bool task_system_process_sensors(void)
{
	task_system_dta_t *p_task_system_dta = &task_system_dta;
	static uint32_t last_sample_count[ID_SNS_QTY];
	task_sensor_data_t sensor_data;
	uint32_t i;
	bool b_new_data = false;
	bool water_low;
	bool solution_low;

	if (false == get_task_sensor_data(&sensor_data))
		return false;

	for (i = 0; i < (uint32_t)ID_SNS_QTY; i++)
	{
		if ((true == sensor_data.raw_valid[i]) &&
			(sensor_data.sample_count[i] != last_sample_count[i]))
		{
			last_sample_count[i] = sensor_data.sample_count[i];
			p_task_system_dta->measures.value[i] =
					task_system_convert((task_sensor_id_t)i, sensor_data.raw[i]);
			p_task_system_dta->measures.valid[i] = true;
			p_task_system_dta->measure_count[i]++;
			b_new_data = true;
		}
	}

	if (false == b_new_data)
		return false;

	water_low = task_system_update_tank(p_task_system_dta->tank_water_low,
										&p_task_system_dta->measures, ID_SNS_TANK_WATER);
	solution_low = task_system_update_tank(p_task_system_dta->tank_solution_low,
										   &p_task_system_dta->measures, ID_SNS_TANK_SOLUTION);

	/* Avisos puntuales al telefono en cada cambio de estado de los tanques */
	if ((true == water_low) && (false == p_task_system_dta->tank_water_low))
		(void)put_event_task_comm(EV_COMM_ALARM_WATER_LOW);

	if ((true == solution_low) && (false == p_task_system_dta->tank_solution_low))
		(void)put_event_task_comm(EV_COMM_ALARM_SOLUTION_LOW);

	if (((true == p_task_system_dta->tank_water_low) || (true == p_task_system_dta->tank_solution_low)) &&
		(false == water_low) && (false == solution_low))
		(void)put_event_task_comm(EV_COMM_ALARM_TANKS_OK);

	p_task_system_dta->tank_water_low = water_low;
	p_task_system_dta->tank_solution_low = solution_low;

	return true;
}

/* Conversion lineal entera (sin float) con saturacion al rango calibrado */
static int32_t task_system_linear(const sensor_calibration_t *p_cal, uint16_t raw)
{
	int32_t span_raw;

	if (raw <= p_cal->raw_min)
		return p_cal->eng_min;
	if (raw >= p_cal->raw_max)
		return p_cal->eng_max;

	span_raw = (int32_t)p_cal->raw_max - (int32_t)p_cal->raw_min;

	return p_cal->eng_min +
		   (((int32_t)raw - (int32_t)p_cal->raw_min) * (p_cal->eng_max - p_cal->eng_min)) / span_raw;
}

/* Eco del ultrasonido [uS] -> nivel del tanque [%].
 * distancia [mm] = eco [uS] * 0,343 mm/uS / 2 (ida y vuelta) = eco * 343 / 2000 */
static int32_t task_system_tank_level(uint16_t echo_us, int32_t empty_mm, int32_t full_mm)
{
	int32_t distance_mm = ((int32_t)echo_us * 343l) / 2000l;
	int32_t level;

	level = ((empty_mm - distance_mm) * 100l) / (empty_mm - full_mm);

	if (level < 0l)
		level = 0l;
	if (level > 100l)
		level = 100l;

	return level;
}

/* Dato crudo de task_sensor -> unidades de system_measures_t */
static int32_t task_system_convert(task_sensor_id_t sensor, uint16_t raw)
{
	int32_t value;

	switch (sensor)
	{
		case ID_SNS_HUMIDITY:
			/* DHT22: humedad x10 -> % redondeado */
			value = ((int32_t)raw + 5l) / 10l;
			break;

		case ID_SNS_TEMPERATURE:
			/* DHT22: temperatura x10, bit 15 = signo -> decimas de C */
			value = (int32_t)(raw & 0x7FFFu);
			if (0u != (raw & 0x8000u))
				value = -value;
			break;

		case ID_SNS_PH:
			value = task_system_linear(&sensor_calibration_ph, raw);
			break;

		case ID_SNS_LIGHT:
			value = task_system_linear(&sensor_calibration_light, raw);
			break;

		case ID_SNS_TANK_WATER:
			value = task_system_tank_level(raw, SYS_TANK_WATER_EMPTY_MM, SYS_TANK_WATER_FULL_MM);
			break;

		case ID_SNS_TANK_SOLUTION:
			value = task_system_tank_level(raw, SYS_TANK_SOL_EMPTY_MM, SYS_TANK_SOL_FULL_MM);
			break;

		default:
			value = 0l;
			break;
	}

	return value;
}

/* Tanque bajo con histeresis: entra por debajo del minimo y sale recien
 * al superar minimo + histeresis. Sin medicion valida no se declara bajo. */
static bool task_system_update_tank(bool was_low, const system_measures_t *p_measures,
									task_sensor_id_t sensor)
{
	int32_t level;
	int32_t min_pct;

	if (false == p_measures->valid[sensor])
		return false;

	level = p_measures->value[sensor];
	min_pct = task_system_dta.config.value[(ID_SNS_TANK_WATER == sensor) ?
										   ID_PARAM_TANK_WATER_MIN : ID_PARAM_TANK_SOLUTION_MIN];

	if (true == was_low)
		return (level < (min_pct + SYS_TANK_LEVEL_HYST_PCT));

	return (level < min_pct);
}

static task_system_st_t task_system_next_state(void)
{
	task_system_dta_t *p_task_system_dta = &task_system_dta;

	if (false == p_task_system_dta->inputs.power_on)
		return ST_SYS_OFF;

	if (true == p_task_system_dta->inputs.setup_latched)
		return ST_SYS_SETUP;

	if ((true == p_task_system_dta->tank_water_low) ||
		(true == p_task_system_dta->tank_solution_low) ||
		(true == p_task_system_dta->valve_fault))
		return ST_SYS_FAULT;

	return (true == p_task_system_dta->inputs.auto_mode) ? ST_SYS_AUTO : ST_SYS_MANUAL;
}

/********************** end of file ******************************************/
