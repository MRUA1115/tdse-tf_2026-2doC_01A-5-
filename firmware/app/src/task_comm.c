/*
 * task_comm.c
 *
 * Task Comm: telemetria unidireccional placa -> telefono a traves del HM-10.
 * Arma las tramas de texto (protocolo en task_comm_attribute.h) y las entrega
 * al driver hm10, de a una linea por vez y sin bloquear.
 *
 * Statechart:
 *   ST_COMM_IDLE    -> hay aviso encolado          / armar aviso, hm10_write  -> ST_COMM_SENDING
 *                   -> estado nuevo o heartbeat    / armar estado, hm10_write -> ST_COMM_SENDING
 *                      (como maximo una linea de estado cada COMM_STATUS_MIN_PERIOD_MS)
 *   ST_COMM_SENDING -> fin de TX (callback)        / contar linea             -> ST_COMM_IDLE
 *                   -> timeout de TX               / hm10_abort, contar error -> ST_COMM_IDLE
 * Los avisos tienen prioridad sobre el estado.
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
#include "hm10.h"
#include "task_comm_attribute.h"
#include "task_comm_interface.h"

/********************** macros and definitions *******************************/
#define DEL_COMM_MIN		(0ul)

/* Formato de cada medicion en la trama, indexado por task_sensor_id_t */
typedef struct
{
	const char	*key;
	uint8_t		decimals;
} comm_field_t;

/********************** internal data declaration ****************************/
task_comm_dta_t task_comm_dta;

/********************** internal functions declaration ***********************/
void task_comm_statechart(void);
static bool task_comm_start_tx(void);
static uint32_t task_comm_format_status(char *p_line, uint32_t size);
static uint32_t task_comm_format_alarm(task_comm_ev_t event, char *p_line, uint32_t size);
static uint32_t task_comm_append_value(char *p_line, uint32_t pos, uint32_t size,
									   int32_t value, uint8_t decimals, bool valid);

/********************** internal data definition *****************************/
const char *p_task_comm 		= "Task Comm (HM-10 BLE Telemetry)";
const char *p_task_comm_ 		= "Non-Blocking Code (UART TX by Interrupt)";
const char *p_task_comm__ 		= "(Update by Time Code, period = 1mS)";

static const comm_field_t comm_field[ID_SNS_QTY] =
{
	{"H",  0u},		/* ID_SNS_HUMIDITY      [%]    */
	{"T",  1u},		/* ID_SNS_TEMPERATURE   [0,1 C] */
	{"PH", 2u},		/* ID_SNS_PH            [0,01]  */
	{"L",  0u},		/* ID_SNS_LIGHT         [%]    */
	{"NA", 0u},		/* ID_SNS_TANK_WATER    [%]    */
	{"NS", 0u}		/* ID_SNS_TANK_SOLUTION [%]    */
};

static const char *comm_mode_name[ST_SYS_QTY] =
{
	"APAGADO",
	"SET_UP",
	"FALLA",
	"MANUAL",
	"AUTO"
};

/********************** external data declaration ****************************/

/********************** external functions definition ************************/
void task_comm_init(void *parameters)
{
	task_comm_dta_t *p_task_comm_dta;
	task_comm_st_t	state;
	task_comm_ev_t	event;
	bool b_event;

	/* Print out: Task Initialized */
	LOGGER_INFO(" ");
	LOGGER_INFO("  %s is running - Tick [mS] = %lu", GET_NAME(task_comm_init), HAL_GetTick());
	LOGGER_INFO("   %s is a %s", GET_NAME(task_comm), p_task_comm);
	LOGGER_INFO("   %s is a %s", GET_NAME(task_comm), p_task_comm_);
	LOGGER_INFO("   %s is a %s", GET_NAME(task_comm), p_task_comm__);

	hm10_init();
	init_event_task_comm();

	/* Update Task Comm Data Pointer */
	p_task_comm_dta = &task_comm_dta;

	/* Init & Print out: Task execution FSM */
	state = ST_COMM_IDLE;
	p_task_comm_dta->state = state;

	event = EV_COMM_IDLE;
	p_task_comm_dta->event = event;

	b_event = false;
	p_task_comm_dta->flag = b_event;

	p_task_comm_dta->tick = DEL_COMM_MIN;
	p_task_comm_dta->tx_tick = DEL_COMM_MIN;
	p_task_comm_dta->status_tick = DEL_COMM_MIN;
	p_task_comm_dta->status_valid = false;
	p_task_comm_dta->status_pending = false;
	p_task_comm_dta->mode = ST_SYS_OFF;
	p_task_comm_dta->lines_sent = 0ul;
	p_task_comm_dta->tx_errors = 0ul;
	p_task_comm_dta->line[0] = '\0';

	LOGGER_INFO("   %s = %lu   %s = %lu   %s = %s",
				GET_NAME(state), (uint32_t)state,
				GET_NAME(event), (uint32_t)event,
				GET_NAME(b_event), (b_event ? "true" : "false"));
}

void task_comm_update(void *parameters)
{
	/* Run Task Statechart */
	task_comm_statechart();
}

void task_comm_statechart(void)
{
	task_comm_dta_t *p_task_comm_dta;
	uint32_t length;

	/* Update Task Comm Data Pointer */
	p_task_comm_dta = &task_comm_dta;

	/* Heartbeat: cuenta regresiva de 1 mS por vuelta */
	if (DEL_COMM_MIN < p_task_comm_dta->tick)
		p_task_comm_dta->tick--;

	if (DEL_COMM_MIN < p_task_comm_dta->status_tick)
		p_task_comm_dta->status_tick--;

	switch (p_task_comm_dta->state)
	{
		case ST_COMM_IDLE:

			/* Tomar un aviso solo si no hay otro pendiente de enviar */
			if ((false == p_task_comm_dta->flag) && (true == any_event_task_comm()))
			{
				p_task_comm_dta->event = get_event_task_comm();
				p_task_comm_dta->flag = true;
			}

			if (true == p_task_comm_dta->flag)
			{
				length = task_comm_format_alarm(p_task_comm_dta->event,
												p_task_comm_dta->line,
												sizeof(p_task_comm_dta->line));
				if (0ul == length)
				{
					p_task_comm_dta->flag = false;	/* evento desconocido */
				}
				else if (true == task_comm_start_tx())
				{
					p_task_comm_dta->flag = false;
					p_task_comm_dta->state = ST_COMM_SENDING;
				}
			}
			else if ((true == p_task_comm_dta->status_valid) &&
					 (DEL_COMM_MIN == p_task_comm_dta->status_tick) &&
					 ((true == p_task_comm_dta->status_pending) ||
					  (DEL_COMM_MIN == p_task_comm_dta->tick)))
			{
				(void)task_comm_format_status(p_task_comm_dta->line,
											  sizeof(p_task_comm_dta->line));
				if (true == task_comm_start_tx())
				{
					p_task_comm_dta->status_pending = false;
					p_task_comm_dta->tick = COMM_HEARTBEAT_MS;
					p_task_comm_dta->status_tick = COMM_STATUS_MIN_PERIOD_MS;
					p_task_comm_dta->state = ST_COMM_SENDING;
				}
			}
			break;

		case ST_COMM_SENDING:

			if (false == hm10_is_busy())
			{
				if (true == hm10_get_error())
					p_task_comm_dta->tx_errors++;
				else
					p_task_comm_dta->lines_sent++;

				p_task_comm_dta->state = ST_COMM_IDLE;
			}
			else if (DEL_COMM_MIN < p_task_comm_dta->tx_tick)
			{
				p_task_comm_dta->tx_tick--;
			}
			else
			{
				hm10_abort();
				p_task_comm_dta->tx_errors++;
				p_task_comm_dta->state = ST_COMM_IDLE;
			}
			break;

		default:

			p_task_comm_dta->tick = DEL_COMM_MIN;
			p_task_comm_dta->state = ST_COMM_IDLE;
			p_task_comm_dta->event = EV_COMM_IDLE;
			p_task_comm_dta->flag = false;
			break;
	}
}

/********************** internal functions definition ************************/
/* Entrega la linea armada al driver. Si la UART esta ocupada o falla,
 * devuelve false y se reintenta en la proxima vuelta. */
static bool task_comm_start_tx(void)
{
	task_comm_dta_t *p_task_comm_dta = &task_comm_dta;
	uint16_t length = (uint16_t)strlen(p_task_comm_dta->line);

	if (HM10_OK != hm10_write(p_task_comm_dta->line, length))
	{
		if (true == hm10_get_error())
			p_task_comm_dta->tx_errors++;
		return false;
	}

	p_task_comm_dta->tx_tick = COMM_TX_TIMEOUT_MS;
	return true;
}

/* EST;M=AUTO;H=41;T=24.5;PH=6.80;L=53;NA=80;NS=35\r\n */
static uint32_t task_comm_format_status(char *p_line, uint32_t size)
{
	task_comm_dta_t *p_task_comm_dta = &task_comm_dta;
	const char *p_mode;
	uint32_t pos;
	uint32_t i;
	int n;

	p_mode = ((uint32_t)p_task_comm_dta->mode < (uint32_t)ST_SYS_QTY) ?
			 comm_mode_name[p_task_comm_dta->mode] : "?";

	n = snprintf(p_line, size, "EST;M=%s", p_mode);
	pos = (0 < n) ? (uint32_t)n : 0ul;

	for (i = 0; (i < (uint32_t)ID_SNS_QTY) && (pos < size); i++)
	{
		n = snprintf(&p_line[pos], size - pos, ";%s=", comm_field[i].key);
		pos += (0 < n) ? (uint32_t)n : 0ul;
		pos = task_comm_append_value(p_line, pos, size,
									 p_task_comm_dta->measures.value[i],
									 comm_field[i].decimals,
									 p_task_comm_dta->measures.valid[i]);
	}

	if (pos < size)
	{
		n = snprintf(&p_line[pos], size - pos, "\r\n");
		pos += (0 < n) ? (uint32_t)n : 0ul;
	}

	/* Truncado por seguridad: nunca exceder el buffer */
	if (size <= pos)
		pos = size - 1ul;

	return pos;
}

static uint32_t task_comm_format_alarm(task_comm_ev_t event, char *p_line, uint32_t size)
{
	const char *p_text;
	int n;

	switch (event)
	{
		case EV_COMM_ALARM_WATER_LOW:		p_text = "TANQUE_AGUA_BAJO";		break;
		case EV_COMM_ALARM_SOLUTION_LOW:	p_text = "TANQUE_SOLUCION_BAJO";	break;
		case EV_COMM_ALARM_TANKS_OK:		p_text = "TANQUES_OK";				break;
		default:							return 0ul;
	}

	n = snprintf(p_line, size, "AVISO;%s\r\n", p_text);
	return (0 < n) ? (uint32_t)n : 0ul;
}

/* Escribe un entero escalado como decimal ("24.5", "-0.5", "6.80") sin usar
 * float, o "-" si la medicion no es valida. Devuelve la nueva posicion. */
static uint32_t task_comm_append_value(char *p_line, uint32_t pos, uint32_t size,
									   int32_t value, uint8_t decimals, bool valid)
{
	int32_t divisor = 1;
	int32_t magnitude;
	uint8_t i;
	int n;

	if (size <= pos)
		return pos;

	if (false == valid)
	{
		n = snprintf(&p_line[pos], size - pos, "-");
	}
	else if (0u == decimals)
	{
		n = snprintf(&p_line[pos], size - pos, "%ld", (long)value);
	}
	else
	{
		for (i = 0u; i < decimals; i++)
			divisor *= 10;

		magnitude = (value < 0) ? -value : value;
		n = snprintf(&p_line[pos], size - pos, "%s%ld.%0*ld",
					 (value < 0) ? "-" : "",
					 (long)(magnitude / divisor),
					 (int)decimals,
					 (long)(magnitude % divisor));
	}

	return pos + ((0 < n) ? (uint32_t)n : 0ul);
}

/********************** end of file ******************************************/
