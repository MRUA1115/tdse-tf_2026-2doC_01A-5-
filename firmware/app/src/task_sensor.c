#include "main.h"
#include "logger.h"
#include "task_sensor.h"
#include "task_sensor_attribute.h"
#include "sensor_driver.h"

task_sensor_dta_t task_sensor_dta;

static const char *sensor_name[ID_SNS_QTY] =
{
    "Humedad",
    "Temperatura",
    "Potenciometro (pH simulado)",
    "Iluminacion",
    "Nivel tanque agua",
    "Nivel tanque solucion"
};

static const uint32_t sensor_scanned_event[ID_SNS_QTY] =
{
    EV_SNS_HUM_SCANNED,
    EV_SNS_TEMP_SCANNED,
    EV_SNS_PH_SCANNED,
    EV_SNS_LIGHT_SCANNED,
    EV_SNS_WATER_LEVEL_SCANNED,
    EV_SNS_SOLUTION_LEVEL_SCANNED
};

static void task_sensor_start_next(void);
static void task_sensor_finish_active(void);

void task_sensor_init(void *parameters)
{
    uint32_t i;
    (void)parameters;

    task_sensor_dta.state = ST_SNS_IDLE;
    task_sensor_dta.active_sensor = ID_SNS_HUMIDITY;
    task_sensor_dta.next_sensor_index = 0U;
    task_sensor_dta.conversion_active = false;
    task_sensor_dta.pending_events = 0UL;

    task_sensor_dta.period_ms[ID_SNS_HUMIDITY] = DEL_SNS_HUMIDITY;
    task_sensor_dta.period_ms[ID_SNS_TEMPERATURE] = DEL_SNS_TEMPERATURE;
    task_sensor_dta.period_ms[ID_SNS_PH] = DEL_SNS_PH;
    task_sensor_dta.period_ms[ID_SNS_LIGHT] = DEL_SNS_LIGHT;
    task_sensor_dta.period_ms[ID_SNS_TANK_WATER] = DEL_SNS_TANK_WATER;
    task_sensor_dta.period_ms[ID_SNS_TANK_SOLUTION] = DEL_SNS_TANK_SOLUTION;

    for (i = 0UL; i < (uint32_t)ID_SNS_QTY; i++)
    {
        task_sensor_dta.elapsed_ms[i] = 0UL;
        task_sensor_dta.force_one[i] = true;
        task_sensor_dta.continuous[i] = false;
        task_sensor_dta.data.raw[i] = 0U;
        task_sensor_dta.data.raw_valid[i] = false;
        task_sensor_dta.data.sample_count[i] = 0UL;
        task_sensor_dta.data.last_update_tick[i] = 0UL;
    }

    if (!sensor_driver_init())
    {
        LOGGER_INFO("task_sensor: error inicializando ADC1");
    }

    /*
     * No se modifica la planificacion ni los periodos de los otros sensores.
     * La adquisicion continua del potenciometro se solicita desde system_init().
     */

    LOGGER_INFO("task_sensor_init: adquisicion configurada para %u canales",
                (unsigned int)ID_SNS_QTY);
}

void task_sensor_update(void *parameters)
{
    uint32_t i;
    (void)parameters;

    /* Incremento saturado de temporizadores, una vez por tick de 1 ms. */
    for (i = 0UL; i < (uint32_t)ID_SNS_QTY; i++)
    {
        if (task_sensor_dta.elapsed_ms[i] < task_sensor_dta.period_ms[i])
        {
            task_sensor_dta.elapsed_ms[i]++;
        }
    }

    if (task_sensor_dta.conversion_active)
    {
        if (sensor_driver_is_ready())
        {
            task_sensor_finish_active();
        }
        return;
    }

    task_sensor_start_next();
}

static void task_sensor_start_next(void)
{
    uint32_t offset;
    uint32_t i;
    bool requested;

    /*
     * Se conserva el planificador round-robin original.
     * El driver actual solamente acepta ID_SNS_PH; los demas sensores
     * mantienen su configuracion y seran atendidos al implementar sus drivers.
     */
    for (offset = 0UL; offset < (uint32_t)ID_SNS_QTY; offset++)
    {
        i = ((uint32_t)task_sensor_dta.next_sensor_index + offset) %
            (uint32_t)ID_SNS_QTY;

        requested = task_sensor_dta.force_one[i] ||
                    task_sensor_dta.continuous[i] ||
                    (task_sensor_dta.elapsed_ms[i] >= task_sensor_dta.period_ms[i]);

        if (!requested)
        {
            continue;
        }

        if (sensor_driver_start((task_sensor_id_t)i))
        {
            task_sensor_dta.force_one[i] = false;
            task_sensor_dta.active_sensor = (task_sensor_id_t)i;
            task_sensor_dta.next_sensor_index =
                (uint8_t)((i + 1UL) % (uint32_t)ID_SNS_QTY);
            task_sensor_dta.conversion_active = true;
            task_sensor_dta.state = ST_SNS_WAITING_CONVERSION;
            return;
        }
        /* Si este canal aun no tiene driver, se prueban los demas. */
    }
}

static void task_sensor_finish_active(void)
{
    uint16_t raw;
    task_sensor_id_t sensor = task_sensor_dta.active_sensor;

    if (sensor_driver_get_raw(&raw))
    {
        task_sensor_dta.data.raw[sensor] = raw;
        task_sensor_dta.data.raw_valid[sensor] = true;
        task_sensor_dta.data.sample_count[sensor]++;
        task_sensor_dta.data.last_update_tick[sensor] = HAL_GetTick();
        task_sensor_dta.elapsed_ms[sensor] = 0UL;

        /* EV_SNS_DATA_READY es general; el segundo evento identifica el canal. */
        task_sensor_dta.pending_events |= EV_SNS_DATA_READY;
        task_sensor_dta.pending_events |= sensor_scanned_event[sensor];

        /*
         * No imprimir cada muestra del potenciometro, del LDR ni de los canales
         * en lectura continua: system.c informa
         * el valor procesado con una frecuencia limitada para no saturar UART.
         * Se conserva el log original para los otros sensores.
         */
        if ((sensor != ID_SNS_PH) && (sensor != ID_SNS_LIGHT) &&
            !task_sensor_dta.continuous[sensor])
        {
            LOGGER_INFO("Sensor %s: ADC raw = %u",
                        sensor_name[sensor], (unsigned int)raw);
        }
    }
    else
    {
        /* Reintentar la adquisicion fallida en una vuelta posterior. */
        task_sensor_dta.force_one[sensor] = true;
    }

    task_sensor_dta.conversion_active = false;
    task_sensor_dta.state = ST_SNS_IDLE;
}
