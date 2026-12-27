#ifndef SENSOR_DRIVER_H_
#define SENSOR_DRIVER_H_

#include <stdbool.h>
#include <stdint.h>
#include "task_sensor_attribute.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Interfaz no bloqueante comun a ADC (pH, LDR), DHT22 y ultrasonido. */
bool sensor_driver_init(void);
bool sensor_driver_start(task_sensor_id_t sensor);
bool sensor_driver_is_ready(void);
bool sensor_driver_get_raw(uint16_t *raw);

/* Reservada para futuras conversiones fisicas/calibraciones. */
bool sensor_driver_convert(task_sensor_id_t sensor, uint16_t raw, float *value);

#ifdef __cplusplus
}
#endif

#endif /* SENSOR_DRIVER_H_ */
