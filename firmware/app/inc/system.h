#ifndef SYSTEM_H_
#define SYSTEM_H_

#include <stdint.h>

/*
 * Configuracion de la prueba del potenciometro como simulador de pH y de luz.
 * Los limites se expresan en centesimas: 550 = 5.50 y 750 = 7.50.
 */
#define SYSTEM_PH_MIN_VALID_X100       (550U)
#define SYSTEM_PH_MAX_VALID_X100       (750U)

/*
 * Rango de luz simulada considerado valido, en porcentaje.
 * PROVISORIO: ajustar al umbral de iluminacion que se defina para la lampara.
 */
#define SYSTEM_LIGHT_MIN_VALID_PCT     (20U)
#define SYSTEM_LIGHT_MAX_VALID_PCT     (80U)

/*
 * Rangos validos de los sensores simulados con el potenciometro
 * (sensor_sim.h). PROVISORIOS: ajustar a los umbrales que se definan.
 * El nivel de tanque es valido por encima del minimo de FALLA de task_system.
 */
#define SYSTEM_HUM_MIN_VALID_PCT       (40U)
#define SYSTEM_HUM_MAX_VALID_PCT       (70U)
#define SYSTEM_TEMP_MIN_VALID_X10      (150L)   /* 15,0 C */
#define SYSTEM_TEMP_MAX_VALID_X10      (300L)   /* 30,0 C */

/* Frecuencia maxima de mensajes por consola. */
#define SYSTEM_SENSOR_LOG_PERIOD_MS    (250UL)

#ifdef __cplusplus
extern "C" {
#endif

/* Llamar una vez, despues de task_sensor_init(). */
void system_init(void);

/* Llamar periodicamente desde el ejecutor, despues de task_sensor_update(). */
void system_update(void);

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_H_ */
