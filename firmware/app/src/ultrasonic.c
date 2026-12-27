/*
 * ultrasonic.c
 *
 * Driver de ultrasonido no bloqueante.
 *
 *  1. Pulso de 10 uS en TRIG (systick_delay_us: 10 uS dentro del tick de 1 mS).
 *  2. El sensor emite la rafaga y pone ECHO en alto mientras espera el eco.
 *  3. TIM2 a 1 MHz captura el flanco de subida y despues el de bajada
 *     (el STM32F1 no captura ambos flancos a la vez: se cambia la polaridad
 *     en la interrupcion). Ancho del pulso = tiempo de ida y vuelta.
 *  4. Sin eco en ULTRASONIC_TIMEOUT_TICKS se informa error.
 */

/********************** inclusions *******************************************/
/* Project includes */
#include "main.h"

/* Application & Tasks includes */
#include "board.h"
#include "systick.h"
#include "ultrasonic.h"

/********************** macros and definitions *******************************/
#define ULTRASONIC_TRIG_US			(10ul)
#define ULTRASONIC_TIMEOUT_TICKS	(40ul)	/* el HC-SR04 corta a ~38 mS sin eco */

typedef enum ultrasonic_st {ST_US_IDLE,
							ST_US_WAIT_RISE,
							ST_US_WAIT_FALL,
							ST_US_DONE,
							ST_US_ERROR} ultrasonic_st_t;

typedef struct
{
	GPIO_TypeDef	*trig_port;
	uint16_t		trig_pin;
	uint32_t		channel;
	uint32_t		it_flag;
} ultrasonic_cfg_t;

typedef struct
{
	volatile ultrasonic_st_t	state;		/* lo avanza la ISR de captura */
	ultrasonic_id_t				active;
	uint32_t					tick;
	uint32_t					last_start_ms;
	bool						started_once;
	volatile uint16_t			rise;
	volatile uint16_t			echo_us;
} ultrasonic_dta_t;

/********************** internal data declaration ****************************/

/********************** internal functions declaration ***********************/

/********************** internal data definition *****************************/
static const ultrasonic_cfg_t ultrasonic_cfg[ULTRASONIC_ID_QTY] =
{
	{US_TRIG_WATER_PORT, US_TRIG_WATER_PIN, TIM_CHANNEL_3, TIM_IT_CC3},
	{US_TRIG_SOLUTION_PORT,  US_TRIG_SOLUTION_PIN,  TIM_CHANNEL_4, TIM_IT_CC4}
};

static ultrasonic_dta_t ultrasonic_dta;

/********************** external data declaration ****************************/
extern TIM_HandleTypeDef htim2;

/********************** external functions definition ************************/
void ultrasonic_init(void)
{
	uint32_t i;

	ultrasonic_dta.state = ST_US_IDLE;
	ultrasonic_dta.active = ULTRASONIC_ID_WATER;
	ultrasonic_dta.tick = 0ul;
	ultrasonic_dta.last_start_ms = 0ul;
	ultrasonic_dta.started_once = false;
	ultrasonic_dta.echo_us = 0u;

	for (i = 0; i < (uint32_t)ULTRASONIC_ID_QTY; i++)
		HAL_GPIO_WritePin(ultrasonic_cfg[i].trig_port, ultrasonic_cfg[i].trig_pin, GPIO_PIN_RESET);

	/* Contador de TIM2 corriendo a 1 MHz; los canales se habilitan por medicion */
	(void)HAL_TIM_Base_Start(&htim2);
}

bool ultrasonic_start(ultrasonic_id_t id)
{
	const ultrasonic_cfg_t *p_cfg;
	uint32_t now = HAL_GetTick();

	if (((uint32_t)id >= (uint32_t)ULTRASONIC_ID_QTY) ||
		(ST_US_WAIT_RISE == ultrasonic_dta.state) || (ST_US_WAIT_FALL == ultrasonic_dta.state))
		return false;

	if ((true == ultrasonic_dta.started_once) &&
		((now - ultrasonic_dta.last_start_ms) < ULTRASONIC_MIN_PERIOD_MS))
		return false;

	p_cfg = &ultrasonic_cfg[id];
	ultrasonic_dta.active = id;
	ultrasonic_dta.last_start_ms = now;
	ultrasonic_dta.started_once = true;
	ultrasonic_dta.tick = ULTRASONIC_TIMEOUT_TICKS;
	ultrasonic_dta.state = ST_US_WAIT_RISE;

	/* Capturar primero el flanco de subida del ECHO */
	__HAL_TIM_SET_CAPTUREPOLARITY(&htim2, p_cfg->channel, TIM_INPUTCHANNELPOLARITY_RISING);
	__HAL_TIM_CLEAR_FLAG(&htim2, p_cfg->it_flag);
	(void)HAL_TIM_IC_Start_IT(&htim2, p_cfg->channel);

	/* Pulso de disparo */
	HAL_GPIO_WritePin(p_cfg->trig_port, p_cfg->trig_pin, GPIO_PIN_SET);
	systick_delay_us(ULTRASONIC_TRIG_US);
	HAL_GPIO_WritePin(p_cfg->trig_port, p_cfg->trig_pin, GPIO_PIN_RESET);

	return true;
}

bool ultrasonic_update(void)
{
	switch (ultrasonic_dta.state)
	{
		case ST_US_WAIT_RISE:
		case ST_US_WAIT_FALL:
			if (0ul < ultrasonic_dta.tick)
			{
				ultrasonic_dta.tick--;
				return false;
			}

			/* Sin eco: fuera de rango, sensor desconectado u obstaculo absorbente */
			(void)HAL_TIM_IC_Stop_IT(&htim2, ultrasonic_cfg[ultrasonic_dta.active].channel);
			ultrasonic_dta.state = ST_US_ERROR;
			return true;

		case ST_US_DONE:
		case ST_US_ERROR:
			return true;

		case ST_US_IDLE:
		default:
			return false;
	}
}

bool ultrasonic_get_raw(uint16_t *p_echo_us)
{
	bool ok = (ST_US_DONE == ultrasonic_dta.state);

	if ((NULL != p_echo_us) && (true == ok))
		*p_echo_us = ultrasonic_dta.echo_us;

	ultrasonic_dta.state = ST_US_IDLE;
	return ((NULL != p_echo_us) && ok);
}

void ultrasonic_capture_callback(TIM_HandleTypeDef *htim)
{
	const ultrasonic_cfg_t *p_cfg;
	uint16_t value;

	if (htim != &htim2)
		return;

	p_cfg = &ultrasonic_cfg[ultrasonic_dta.active];
	value = (uint16_t)HAL_TIM_ReadCapturedValue(htim, p_cfg->channel);

	if (ST_US_WAIT_RISE == ultrasonic_dta.state)
	{
		ultrasonic_dta.rise = value;
		__HAL_TIM_SET_CAPTUREPOLARITY(htim, p_cfg->channel, TIM_INPUTCHANNELPOLARITY_FALLING);
		ultrasonic_dta.state = ST_US_WAIT_FALL;
	}
	else if (ST_US_WAIT_FALL == ultrasonic_dta.state)
	{
		/* Resta en 16 bits: valida aunque el contador haya dado la vuelta */
		ultrasonic_dta.echo_us = (uint16_t)(value - ultrasonic_dta.rise);
		(void)HAL_TIM_IC_Stop_IT(htim, p_cfg->channel);
		ultrasonic_dta.state = ST_US_DONE;
	}
}

/********************** end of file ******************************************/
