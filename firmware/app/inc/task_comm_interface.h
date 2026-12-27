/*
 * task_comm_interface.h
 *
 * Interfaz de task_comm hacia las demas tareas. task_system decide QUE se
 * informa; task_comm decide COMO se arma la trama y cuando se transmite.
 */

#ifndef TASK_COMM_INTERFACE_H_
#define TASK_COMM_INTERFACE_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/
#include <stdbool.h>

#include "task_comm_attribute.h"

/********************** macros ***********************************************/

/********************** typedef **********************************************/

/********************** external data declaration ****************************/

/********************** external functions declaration ***********************/
void init_event_task_comm(void);

/* Avisos puntuales: se encolan y se envian todos, en orden */
bool put_event_task_comm(task_comm_ev_t event);
task_comm_ev_t get_event_task_comm(void);
bool any_event_task_comm(void);

/* Estado: se guarda solo el ultimo (el mas nuevo reemplaza al anterior) */
void put_status_task_comm(task_system_st_t mode, const system_measures_t *p_measures);

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* TASK_COMM_INTERFACE_H_ */

/********************** end of file ******************************************/
