#ifndef TASK_SENSOR_ATTRIBUTE_H_
#define TASK_SENSOR_ATTRIBUTE_H_

#include <stdbool.h>
#include <stdint.h>

/*
 * Canales del sistema.
 * En la prueba actual solamente ID_SNS_PH tiene driver implementado:
 * representa el potenciometro conectado a PA0 / ADC1_IN0.
 *
 * Se conservan los otros identificadores, eventos y periodos para no
 * alterar la arquitectura prevista para los demas sensores.
 */
#define DEL_SNS_HUMIDITY        (1800000UL)  /* 1800 s = 30 min */
#define DEL_SNS_TEMPERATURE     (900000UL)   /* 900 s = 15 min */
#define DEL_SNS_PH              (14400000UL) /* 14400 s = 4 h */
#define DEL_SNS_LIGHT           (14400000UL) /* 14400 s = 4 h */
#define DEL_SNS_TANK_WATER      (3600000UL)  /* 3600 s = 1 h */
#define DEL_SNS_TANK_SOLUTION   (3600000UL)  /* 3600 s = 1 h */

typedef enum
{
    ID_SNS_HUMIDITY = 0,
    ID_SNS_TEMPERATURE,
    ID_SNS_PH,
    ID_SNS_LIGHT,
    ID_SNS_TANK_WATER,
    ID_SNS_TANK_SOLUTION,
    ID_SNS_QTY
} task_sensor_id_t;

/* Eventos de finalizacion: cada muestra genera EV_SNS_DATA_READY y su evento propio. */
typedef enum
{
    EV_SNS_DATA_READY             = (1UL << 0),
    EV_SNS_HUM_SCANNED            = (1UL << 1),
    EV_SNS_TEMP_SCANNED           = (1UL << 2),
    EV_SNS_PH_SCANNED             = (1UL << 3),
    EV_SNS_LIGHT_SCANNED          = (1UL << 4),
    EV_SNS_WATER_LEVEL_SCANNED    = (1UL << 5),
    EV_SNS_SOLUTION_LEVEL_SCANNED = (1UL << 6)
} task_sensor_ev_t;

#define EV_SNS_ALL (EV_SNS_DATA_READY | EV_SNS_HUM_SCANNED | EV_SNS_TEMP_SCANNED | \
                               EV_SNS_PH_SCANNED | EV_SNS_LIGHT_SCANNED | \
                               EV_SNS_WATER_LEVEL_SCANNED | EV_SNS_SOLUTION_LEVEL_SCANNED)

typedef enum
{
    ST_SNS_IDLE = 0,
    ST_SNS_WAITING_CONVERSION
} task_sensor_st_t;

typedef struct
{
    uint16_t raw[ID_SNS_QTY];
    bool raw_valid[ID_SNS_QTY];
    uint32_t sample_count[ID_SNS_QTY];
    uint32_t last_update_tick[ID_SNS_QTY];
} task_sensor_data_t;

typedef struct
{
    task_sensor_st_t state;
    uint32_t elapsed_ms[ID_SNS_QTY];
    uint32_t period_ms[ID_SNS_QTY];
    task_sensor_id_t active_sensor;
    uint8_t next_sensor_index;
    bool conversion_active;
    bool force_one[ID_SNS_QTY];
    bool continuous[ID_SNS_QTY];
    uint32_t pending_events;
    task_sensor_data_t data;
} task_sensor_dta_t;

extern task_sensor_dta_t task_sensor_dta;

#endif /* TASK_SENSOR_ATTRIBUTE_H_ */
