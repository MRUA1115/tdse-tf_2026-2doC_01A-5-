/*
 * dht22.c
 *
 * Driver DHT22 no bloqueante.
 *
 * Secuencia (tiempos de la hoja de datos):
 *   1. El micro pone la linea en bajo >= 1 mS (se usan 2 mS: dos ticks).
 *   2. Libera la linea y el sensor responde: 80 uS bajo + 80 uS alto.
 *   3. Envia 40 bits: cada bit es 50 uS bajo + 26..28 uS alto ("0") o
 *      70 uS alto ("1"). Luego 50 uS bajo y libera.
 *
 * El STM32F1 no captura ambos flancos en hardware, asi que se capturan solo
 * los flancos de bajada con TIM3 a 1 MHz. Entre flancos de bajada consecutivos:
 *   respuesta -> primer bit : ~160 uS (se descarta)
 *   bit "0"                 : ~76 uS
 *   bit "1"                 : ~120 uS
 * Se toma "1" si el intervalo supera DHT22_BIT_THRESHOLD_US.
 */

/********************** inclusions *******************************************/
/* Project includes */
#include "main.h"

/* Application & Tasks includes */
#include "board.h"
#include "dht22.h"

/********************** macros and definitions *******************************/
#define DHT22_START_LOW_TICKS		(2ul)		/* mS en bajo del pulso de inicio */
#define DHT22_TIMEOUT_TICKS			(10ul)		/* la trama completa dura ~5 mS */
#define DHT22_EDGES_QTY				(42u)		/* respuesta + inicio bit0 + 40 bits */
#define DHT22_BIT_THRESHOLD_US		(98u)		/* entre 76 uS ("0") y 120 uS ("1") */

typedef enum dht22_st {ST_DHT22_IDLE,
					   ST_DHT22_START_LOW,
					   ST_DHT22_RECEIVING,
					   ST_DHT22_DONE,
					   ST_DHT22_ERROR} dht22_st_t;

typedef struct
{
	GPIO_TypeDef	*port;
	uint16_t		pin;
	uint32_t		channel;
	uint32_t		it_flag;
} dht22_cfg_t;

typedef struct
{
	dht22_st_t			state;
	dht22_id_t			active;
	uint32_t			tick;
	uint32_t			last_start_ms[DHT22_ID_QTY];
	bool				started_once[DHT22_ID_QTY];
	volatile uint8_t	edges;
	volatile uint16_t	capture[DHT22_EDGES_QTY];
	uint8_t				frame[5];
} dht22_dta_t;

/********************** internal data declaration ****************************/

/********************** internal functions declaration ***********************/
static void dht22_pin_output_low(dht22_id_t id);
static void dht22_pin_input(dht22_id_t id);
static void dht22_stop_capture(dht22_id_t id);
static bool dht22_decode(void);

/********************** internal data definition *****************************/
static const dht22_cfg_t dht22_cfg[DHT22_ID_QTY] =
{
	{DHT22_HUM_PORT,  DHT22_HUM_PIN,  TIM_CHANNEL_1, TIM_IT_CC1},
	{DHT22_TEMP_PORT, DHT22_TEMP_PIN, TIM_CHANNEL_2, TIM_IT_CC2}
};

static dht22_dta_t dht22_dta;

/********************** external data declaration ****************************/
extern TIM_HandleTypeDef htim3;

/********************** external functions definition ************************/
void dht22_init(void)
{
	uint32_t i;

	dht22_dta.state = ST_DHT22_IDLE;
	dht22_dta.active = DHT22_ID_HUM;
	dht22_dta.tick = 0ul;
	dht22_dta.edges = 0u;

	for (i = 0; i < (uint32_t)DHT22_ID_QTY; i++)
	{
		dht22_dta.last_start_ms[i] = 0ul;
		dht22_dta.started_once[i] = false;
		dht22_pin_input((dht22_id_t)i);		/* linea liberada (pull-up) */
	}

	/* Contador de TIM3 corriendo a 1 MHz; los canales se habilitan por lectura */
	(void)HAL_TIM_Base_Start(&htim3);
}

bool dht22_start(dht22_id_t id)
{
	uint32_t now = HAL_GetTick();

	if (((uint32_t)id >= (uint32_t)DHT22_ID_QTY) ||
		((ST_DHT22_START_LOW == dht22_dta.state) || (ST_DHT22_RECEIVING == dht22_dta.state)))
		return false;

	if ((true == dht22_dta.started_once[id]) &&
		((now - dht22_dta.last_start_ms[id]) < DHT22_MIN_PERIOD_MS))
		return false;

	dht22_dta.active = id;
	dht22_dta.last_start_ms[id] = now;
	dht22_dta.started_once[id] = true;
	dht22_dta.edges = 0u;
	dht22_dta.tick = DHT22_START_LOW_TICKS;

	dht22_pin_output_low(id);
	dht22_dta.state = ST_DHT22_START_LOW;

	return true;
}

bool dht22_update(void)
{
	const dht22_cfg_t *p_cfg = &dht22_cfg[dht22_dta.active];

	switch (dht22_dta.state)
	{
		case ST_DHT22_START_LOW:
			if (0ul < dht22_dta.tick)
				dht22_dta.tick--;

			if (0ul == dht22_dta.tick)
			{
				/* Liberar la linea y capturar los flancos de bajada del sensor */
				dht22_pin_input(dht22_dta.active);
				__HAL_TIM_SET_CAPTUREPOLARITY(&htim3, p_cfg->channel, TIM_INPUTCHANNELPOLARITY_FALLING);
				__HAL_TIM_CLEAR_FLAG(&htim3, p_cfg->it_flag);
				(void)HAL_TIM_IC_Start_IT(&htim3, p_cfg->channel);
				dht22_dta.tick = DHT22_TIMEOUT_TICKS;
				dht22_dta.state = ST_DHT22_RECEIVING;
			}
			return false;

		case ST_DHT22_RECEIVING:
			if (DHT22_EDGES_QTY <= dht22_dta.edges)
			{
				dht22_stop_capture(dht22_dta.active);
				dht22_dta.state = (true == dht22_decode()) ? ST_DHT22_DONE : ST_DHT22_ERROR;
				return true;
			}

			if (0ul < dht22_dta.tick)
			{
				dht22_dta.tick--;
				return false;
			}

			/* Sensor ausente o trama incompleta */
			dht22_stop_capture(dht22_dta.active);
			dht22_dta.state = ST_DHT22_ERROR;
			return true;

		case ST_DHT22_DONE:
		case ST_DHT22_ERROR:
			return true;

		case ST_DHT22_IDLE:
		default:
			return false;
	}
}

bool dht22_get_raw(dht22_word_t word, uint16_t *p_raw)
{
	bool ok = (ST_DHT22_DONE == dht22_dta.state);

	if ((NULL != p_raw) && (true == ok))
	{
		*p_raw = (DHT22_WORD_HUMIDITY == word) ?
				 (uint16_t)(((uint16_t)dht22_dta.frame[0] << 8) | dht22_dta.frame[1]) :
				 (uint16_t)(((uint16_t)dht22_dta.frame[2] << 8) | dht22_dta.frame[3]);
	}

	dht22_dta.state = ST_DHT22_IDLE;
	return ((NULL != p_raw) && ok);
}

void dht22_capture_callback(TIM_HandleTypeDef *htim)
{
	const dht22_cfg_t *p_cfg;

	if ((htim != &htim3) || (ST_DHT22_RECEIVING != dht22_dta.state))
		return;

	p_cfg = &dht22_cfg[dht22_dta.active];

	if (dht22_dta.edges < DHT22_EDGES_QTY)
		dht22_dta.capture[dht22_dta.edges++] =
				(uint16_t)HAL_TIM_ReadCapturedValue(htim, p_cfg->channel);
}

/********************** internal functions definition ************************/
static void dht22_pin_output_low(dht22_id_t id)
{
	GPIO_InitTypeDef gpio = {0};

	HAL_GPIO_WritePin(dht22_cfg[id].port, dht22_cfg[id].pin, GPIO_PIN_RESET);
	gpio.Pin = dht22_cfg[id].pin;
	gpio.Mode = GPIO_MODE_OUTPUT_OD;		/* open-drain: el pull-up es externo */
	gpio.Pull = GPIO_NOPULL;
	gpio.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(dht22_cfg[id].port, &gpio);
}

static void dht22_pin_input(dht22_id_t id)
{
	GPIO_InitTypeDef gpio = {0};

	gpio.Pin = dht22_cfg[id].pin;
	gpio.Mode = GPIO_MODE_INPUT;			/* entrada del canal de captura */
	gpio.Pull = GPIO_NOPULL;
	HAL_GPIO_Init(dht22_cfg[id].port, &gpio);
}

static void dht22_stop_capture(dht22_id_t id)
{
	(void)HAL_TIM_IC_Stop_IT(&htim3, dht22_cfg[id].channel);
}

/* Arma los 5 bytes a partir de los intervalos entre flancos y verifica el checksum */
static bool dht22_decode(void)
{
	uint8_t bit;
	uint16_t interval;
	uint8_t sum;

	for (bit = 0u; bit < 5u; bit++)
		dht22_dta.frame[bit] = 0u;

	/* capture[0]: inicio de la respuesta, capture[1]: inicio del bit 0 */
	for (bit = 0u; bit < 40u; bit++)
	{
		interval = (uint16_t)(dht22_dta.capture[bit + 2u] - dht22_dta.capture[bit + 1u]);

		dht22_dta.frame[bit / 8u] <<= 1;
		if (DHT22_BIT_THRESHOLD_US < interval)
			dht22_dta.frame[bit / 8u] |= 1u;
	}

	sum = (uint8_t)(dht22_dta.frame[0] + dht22_dta.frame[1] +
					dht22_dta.frame[2] + dht22_dta.frame[3]);

	return (sum == dht22_dta.frame[4]);
}

/********************** end of file ******************************************/
