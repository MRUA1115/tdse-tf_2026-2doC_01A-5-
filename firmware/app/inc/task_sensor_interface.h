#ifndef TASK_SENSOR_INTERFACE_H_
#define TASK_SENSOR_INTERFACE_H_

#include <stdbool.h>
#include <stdint.h>
#include "task_sensor_attribute.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Solicita una adquisicion inmediata. */
bool put_event_task_sensor_scan(task_sensor_id_t sensor);
void put_event_task_sensor_scan_all(void);

/* Habilita/deshabilita adquisicion continua de un canal. */
bool put_event_task_sensor_set_continuous(task_sensor_id_t sensor, bool enabled);

/* Devuelve y consume todos los eventos pendientes (interfaz original). */
uint32_t get_task_sensor_events(void);

/*
 * Devuelve y consume solamente los eventos incluidos en mask.
 * Los eventos de otros sensores permanecen pendientes.
 */
uint32_t get_task_sensor_events_mask(uint32_t mask);

/* Copia las ultimas muestras ADC disponibles, sin conversion fisica. */
bool get_task_sensor_data(task_sensor_data_t *destination);

#ifdef __cplusplus
}
#endif

#endif /* TASK_SENSOR_INTERFACE_H_ */
