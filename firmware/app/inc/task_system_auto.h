/*
 * task_system_auto.h
 *
 * Control del modo AUTOMATICO. Parte interna de task_system.
 */

#ifndef TASK_SYSTEM_AUTO_H_
#define TASK_SYSTEM_AUTO_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/
#include <stdbool.h>
#include <stdint.h>

#include "task_system_attribute.h"

/********************** external functions declaration ***********************/
void task_system_auto_reset(void);
void task_system_auto_update(void);
const char *task_system_auto_status(void);

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* TASK_SYSTEM_AUTO_H_ */

/********************** end of file ******************************************/
