/*
 * hm10.c
 *
 * Driver del modulo HM-10 (BLE) como puente UART transparente.
 * Transmision no bloqueante por interrupcion (HAL_UART_Transmit_IT);
 * el fin de transmision llega por HAL_UART_TxCpltCallback (ver app_it.c).
 */

/********************** inclusions *******************************************/
/* Project includes */
#include "main.h"

/* Demo includes */
#include "logger.h"

/* Application & Tasks includes */
#include "board.h"
#include "hm10.h"

/********************** macros and definitions *******************************/

/********************** internal data declaration ****************************/
typedef struct
{
	UART_HandleTypeDef	*huart;
	volatile bool		tx_busy;	/* escrito en ISR, leido en task_comm */
	volatile bool		tx_error;
	uint8_t				tx_buffer[HM10_TX_BUFFER_SIZE];
} hm10_dta_t;

/********************** internal functions declaration ***********************/

/********************** internal data definition *****************************/
static hm10_dta_t hm10_dta;

/********************** external data declaration ****************************/
extern UART_HandleTypeDef HM10_HUART;

/********************** external functions definition ************************/
void hm10_init(void)
{
	hm10_dta.huart = &HM10_HUART;
	hm10_dta.tx_busy = false;
	hm10_dta.tx_error = false;
}

hm10_status_t hm10_write(const char *p_data, uint16_t length)
{
	uint16_t i;

	if ((NULL == p_data) || (0u == length) || (HM10_TX_BUFFER_SIZE < length))
		return HM10_ERROR;

	if (true == hm10_dta.tx_busy)
		return HM10_BUSY;

	/* Copia local: el llamador puede reutilizar su buffer enseguida */
	for (i = 0u; i < length; i++)
		hm10_dta.tx_buffer[i] = (uint8_t)p_data[i];

	hm10_dta.tx_busy = true;
	hm10_dta.tx_error = false;

	if (HAL_OK != HAL_UART_Transmit_IT(hm10_dta.huart, hm10_dta.tx_buffer, length))
	{
		hm10_dta.tx_busy = false;
		hm10_dta.tx_error = true;
		return HM10_ERROR;
	}

	return HM10_OK;
}

bool hm10_is_busy(void)
{
	return hm10_dta.tx_busy;
}

bool hm10_get_error(void)
{
	bool error = hm10_dta.tx_error;

	hm10_dta.tx_error = false;
	return error;
}

void hm10_abort(void)
{
	(void)HAL_UART_AbortTransmit_IT(hm10_dta.huart);
	hm10_dta.tx_busy = false;
}

void hm10_tx_cplt_callback(UART_HandleTypeDef *huart)
{
	if (huart == hm10_dta.huart)
		hm10_dta.tx_busy = false;
}

void hm10_error_callback(UART_HandleTypeDef *huart)
{
	if (huart == hm10_dta.huart)
	{
		hm10_dta.tx_error = true;
		hm10_dta.tx_busy = false;
	}
}

/********************** end of file ******************************************/
