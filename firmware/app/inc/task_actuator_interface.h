/*
 * task_actuator_interface.h
 */

#ifndef TASK_ACTUATOR_INTERFACE_H_
#define TASK_ACTUATOR_INTERFACE_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/
#include <stdbool.h>

#include "task_actuator_attribute.h"

/********************** external functions declaration ***********************/
void put_event_task_actuator(task_actuator_ev_t event, task_actuator_id_t identifier);
bool is_on_task_actuator(task_actuator_id_t identifier);

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* TASK_ACTUATOR_INTERFACE_H_ */

/********************** end of file ******************************************/
