/*
 * task_input_attribute.h
 *
 * Datos de task_input: botones NEXT/OK/BACK, pulsador enclavado SET_UP y
 * DIP switches ON/OFF y MAN/AUTO. Basada en task_sensor del TP3 (Actividad 04).
 */

#ifndef TASK_INPUT_ATTRIBUTE_H_
#define TASK_INPUT_ATTRIBUTE_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/
#include <stdbool.h>
#include <stdint.h>

#include "main.h"
#include "task_system_attribute.h"

/********************** macros ***********************************************/

/********************** typedef **********************************************/
/* Events to excite Task Input */
typedef enum task_input_ev {EV_BTN_UP,
							EV_BTN_DOWN} task_input_ev_t;

/* States of Task Input */
typedef enum task_input_st {ST_BTN_UP,
							ST_BTN_FALLING,
							ST_BTN_DOWN,
							ST_BTN_RISING} task_input_st_t;

/* Identifier of Task Input */
typedef enum task_input_id {ID_BTN_NEXT,
							ID_BTN_OK,
							ID_BTN_BACK,
							ID_SW_SETUP,
							ID_DIP_POWER,
							ID_DIP_MODE} task_input_id_t;

/* signal_down: evento para task_system al presionar / cerrar la llave.
 * signal_up:   evento al soltar / abrir (EV_SYS_IDLE = no avisar).
 * Los botones avisan solo al presionar; las llaves avisan en ambos sentidos. */
typedef struct
{
	task_input_id_t		identifier;
	GPIO_TypeDef *		gpio_port;
	uint16_t			pin;
	GPIO_PinState		pressed;
	uint32_t			tick_max;
	task_system_ev_t	signal_up;
	task_system_ev_t	signal_down;
} task_input_cfg_t;

typedef struct
{
	uint32_t			tick;
	task_input_st_t		state;
	task_input_ev_t		event;
} task_input_dta_t;

/********************** external data declaration ****************************/
extern task_input_dta_t task_input_dta_list[];

/********************** external functions declaration ***********************/

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* TASK_INPUT_ATTRIBUTE_H_ */

/********************** end of file ******************************************/
