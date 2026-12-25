/*
 * task_system_dose.h
 *
 * Entrega de un volumen con la valvula de riego o la de solucion.
 * Parte interna de task_system.
 */

#ifndef TASK_SYSTEM_DOSE_H_
#define TASK_SYSTEM_DOSE_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/
#include <stdbool.h>
#include <stdint.h>

#include "task_system_attribute.h"

/********************** external functions declaration ***********************/
bool task_system_dose_start(task_actuator_id_t valve, int32_t volume_ml);
void task_system_dose_stop(void);
void task_system_dose_update(void);
void task_system_dose_clear(void);
int32_t task_system_dose_delivered_ml(void);
int32_t task_system_dose_available_ml(task_actuator_id_t valve);

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* TASK_SYSTEM_DOSE_H_ */

/********************** end of file ******************************************/
