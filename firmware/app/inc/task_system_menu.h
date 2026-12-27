/*
 * task_system_menu.h
 *
 * Menus de MANUAL y SET_UP, dosis manual y pantallas del LCD.
 * Parte interna de task_system (la usa solo task_system.c).
 */

#ifndef TASK_SYSTEM_MENU_H_
#define TASK_SYSTEM_MENU_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/
#include <stdbool.h>
#include <stdint.h>

#include "task_system_attribute.h"

/********************** external functions declaration ***********************/
void task_system_config_default(system_config_t *p_config);
bool task_system_config_check(const system_config_t *p_config);
void task_system_menu_reset(void);
void task_system_menu_event(task_system_ev_t event);
void task_system_menu_update(void);

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* TASK_SYSTEM_MENU_H_ */

/********************** end of file ******************************************/
