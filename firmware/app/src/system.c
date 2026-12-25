#include "main.h"
#include "logger.h"
#include "system.h"
#include "task_sensor_interface.h"
#include "task_sensor_attribute.h"
#include "task_system_attribute.h"
#include "sensor_sim.h"

static uint32_t last_sensor_log_tick = 0UL;
static uint8_t first_sensor_log = 1U;
static uint32_t last_light_log_tick = 0UL;
static uint8_t first_light_log = 1U;
static uint32_t last_sim_log_tick[ID_SNS_QTY];
static uint8_t first_sim_log[ID_SNS_QTY];

/* Eco del ultrasonido [uS] -> nivel [%], con la geometria de task_system */
static int32_t system_tank_level_pct(uint16_t echo_us, int32_t empty_mm, int32_t full_mm)
{
    int32_t distance_mm = ((int32_t)echo_us * 343L) / 2000L;
    int32_t level = ((empty_mm - distance_mm) * 100L) / (empty_mm - full_mm);

    if (level < 0L)
    {
        level = 0L;
    }
    if (level > 100L)
    {
        level = 100L;
    }
    return level;
}

static void system_sim_update(task_sensor_id_t sensor, const task_sensor_data_t *p_data)
{
    uint32_t now = HAL_GetTick();
    uint16_t raw;
    int32_t value;
    int32_t magnitude;
    const char *status;

    if (!p_data->raw_valid[sensor])
    {
        return;
    }

    if (!first_sim_log[sensor] && ((now - last_sim_log_tick[sensor]) < SYSTEM_SENSOR_LOG_PERIOD_MS))
    {
        return;
    }

    raw = p_data->raw[sensor];

    switch (sensor)
    {
        case ID_SNS_HUMIDITY:
            /* Palabra del DHT22: humedad x10 */
            status = ((raw >= SYSTEM_HUM_MIN_VALID_PCT * 10U) &&
                      (raw <= SYSTEM_HUM_MAX_VALID_PCT * 10U)) ? "VALIDA" : "NO VALIDA";
            LOGGER_INFO("DHT22 PA6: raw=%u | Humedad simulada=%u.%u%%%% | %s",
                        (unsigned int)raw, (unsigned int)(raw / 10U),
                        (unsigned int)(raw % 10U), status);
            break;

        case ID_SNS_TEMPERATURE:
            /* Palabra del DHT22: temperatura x10, bit 15 = signo */
            value = (int32_t)(raw & 0x7FFFU);
            if ((raw & 0x8000U) != 0U)
            {
                value = -value;
            }
            magnitude = (value < 0L) ? -value : value;
            status = ((value >= SYSTEM_TEMP_MIN_VALID_X10) &&
                      (value <= SYSTEM_TEMP_MAX_VALID_X10)) ? "VALIDA" : "NO VALIDA";
            LOGGER_INFO("DHT22 PA7: raw=0x%04X | Temperatura simulada=%s%ld.%ld C | %s",
                        (unsigned int)raw, (value < 0L) ? "-" : "",
                        (long)(magnitude / 10L), (long)(magnitude % 10L), status);
            break;

        case ID_SNS_TANK_WATER:
            value = system_tank_level_pct(raw, SYS_TANK_WATER_EMPTY_MM, SYS_TANK_WATER_FULL_MM);
            status = (value >= SYS_TANK_LEVEL_MIN_PCT) ? "VALIDA" : "NO VALIDA";
            LOGGER_INFO("HC-SR04 PB10: eco=%u us | %u mm | Nivel de agua simulado=%ld%%%% | %s",
                        (unsigned int)raw, (unsigned int)(((uint32_t)raw * 343UL) / 2000UL),
                        (long)value, status);
            break;

        case ID_SNS_TANK_SOLUTION:
            value = system_tank_level_pct(raw, SYS_TANK_SOL_EMPTY_MM, SYS_TANK_SOL_FULL_MM);
            status = (value >= SYS_TANK_LEVEL_MIN_PCT) ? "VALIDA" : "NO VALIDA";
            LOGGER_INFO("HC-SR04 PB11: eco=%u us | %u mm | Nivel de solucion simulado=%ld%%%% | %s",
                        (unsigned int)raw, (unsigned int)(((uint32_t)raw * 343UL) / 2000UL),
                        (long)value, status);
            break;

        default:
            return;
    }

    last_sim_log_tick[sensor] = now;
    first_sim_log[sensor] = 0U;
}

static uint16_t system_ph_convert_raw_to_x100(uint16_t raw)
{
    /*
     * Modelo de simulacion lineal:
     * ADC = 0    -> pH simulado = 0.00
     * ADC = 4095 -> pH simulado = 14.00
     *
     * No es una calibracion de un electrodo real de pH.
     */
    return (uint16_t)((1400UL * (uint32_t)raw + 2047UL) / 4095UL);
}

static uint16_t system_light_convert_raw_to_pct(uint16_t raw)
{
    /*
     * Modelo lineal de prueba para el LDR (o el potenciometro en PA1):
     * ADC = 0 -> 0 %, ADC = 4095 -> 100 %.
     */
    return (uint16_t)((100UL * (uint32_t)raw + 2047UL) / 4095UL);
}

static void system_light_update(const task_sensor_data_t *p_data)
{
    uint32_t now;
    uint32_t voltage_mV;
    uint16_t raw;
    uint16_t light_pct;
    const char *status;

    if (!p_data->raw_valid[ID_SNS_LIGHT])
    {
        return;
    }

    raw = p_data->raw[ID_SNS_LIGHT];
    light_pct = system_light_convert_raw_to_pct(raw);

    if ((light_pct >= SYSTEM_LIGHT_MIN_VALID_PCT) &&
        (light_pct <= SYSTEM_LIGHT_MAX_VALID_PCT))
    {
        status = "VALIDA";
    }
    else
    {
        status = "NO VALIDA";
    }

    voltage_mV = (3300UL * (uint32_t)raw + 2047UL) / 4095UL;
    now = HAL_GetTick();

    if (first_light_log ||
        ((now - last_light_log_tick) >= SYSTEM_SENSOR_LOG_PERIOD_MS))
    {
        /* %%%% porque logger_log_print_() pasa el texto como formato de printf */
        LOGGER_INFO("LDR PA1: ADC=%u | Vin=%u.%03u V | Luz simulada=%u%%%% | %s",
                    (unsigned int)raw,
                    (unsigned int)(voltage_mV / 1000UL),
                    (unsigned int)(voltage_mV % 1000UL),
                    (unsigned int)light_pct,
                    status);

        last_light_log_tick = now;
        first_light_log = 0U;
    }
}

void system_init(void)
{
    last_sensor_log_tick = 0UL;
    first_sensor_log = 1U;
    last_light_log_tick = 0UL;
    first_light_log = 1U;
    {
        uint32_t i;

        for (i = 0UL; i < (uint32_t)ID_SNS_QTY; i++)
        {
            last_sim_log_tick[i] = 0UL;
            first_sim_log[i] = 1U;
        }
    }

#if (1 == SENSOR_SIMULATION_ENABLE)
    /* Sensores digitales simulados con el potenciometro: lectura continua,
     * cada uno en su pin (PA6 humedad, PA7 temp, PB10 tanque agua, PB11 sol). */
    (void)put_event_task_sensor_set_continuous(ID_SNS_HUMIDITY, true);
    (void)put_event_task_sensor_set_continuous(ID_SNS_TEMPERATURE, true);
    (void)put_event_task_sensor_set_continuous(ID_SNS_TANK_WATER, true);
    (void)put_event_task_sensor_set_continuous(ID_SNS_TANK_SOLUTION, true);
    LOGGER_INFO("SYSTEM: simulacion: PA6 hum, PA7 temp, PB10 agua, PB11 sol");
#endif

    /*
     * El potenciometro se lee continuamente para poder observar el cambio
     * al girarlo. No se modifican los flags de los otros sensores.
     */
    if (!put_event_task_sensor_set_continuous(ID_SNS_PH, true))
    {
    	LOGGER_INFO("SYSTEM: error al iniciar ADC");
    }

    /* Lectura continua del LDR en PA1 (se puede probar con el potenciometro). */
    if (!put_event_task_sensor_set_continuous(ID_SNS_LIGHT, true))
    {
        LOGGER_INFO("SYSTEM: error al iniciar lectura de PA1");
    }

    LOGGER_INFO("SYSTEM: prueba de potenciometro PA0 y LDR PA1 iniciada");
    LOGGER_INFO("SYSTEM: rango pH simulado valido = %u.%02u a %u.%02u",
                (unsigned int)(SYSTEM_PH_MIN_VALID_X100 / 100U),
                (unsigned int)(SYSTEM_PH_MIN_VALID_X100 % 100U),
                (unsigned int)(SYSTEM_PH_MAX_VALID_X100 / 100U),
                (unsigned int)(SYSTEM_PH_MAX_VALID_X100 % 100U));
    LOGGER_INFO("SYSTEM: rango de luz simulada valido = %u a %u",
                (unsigned int)SYSTEM_LIGHT_MIN_VALID_PCT,
                (unsigned int)SYSTEM_LIGHT_MAX_VALID_PCT);
}

void system_update(void)
{
    uint32_t events;
    uint32_t now;
    uint32_t voltage_mV;
    uint16_t raw;
    uint16_t ph_x100;
    task_sensor_data_t sensor_data;
    const char *status;

    /*
     * Consumir los eventos de los sensores que muestra esta prueba.
     * Los eventos de los otros sensores quedan pendientes para sus futuros
     * consumidores y no se pierden por esta prueba.
     */
    events = get_task_sensor_events_mask(EV_SNS_PH_SCANNED | EV_SNS_LIGHT_SCANNED |
                                         EV_SNS_HUM_SCANNED | EV_SNS_TEMP_SCANNED |
                                         EV_SNS_WATER_LEVEL_SCANNED | EV_SNS_SOLUTION_LEVEL_SCANNED);

    if (events == 0UL)
    {
        return;
    }

    if (!get_task_sensor_data(&sensor_data))
    {
        return;
    }

    if ((events & EV_SNS_LIGHT_SCANNED) != 0UL)
    {
        system_light_update(&sensor_data);
    }

    if ((events & EV_SNS_HUM_SCANNED) != 0UL)
    {
        system_sim_update(ID_SNS_HUMIDITY, &sensor_data);
    }
    if ((events & EV_SNS_TEMP_SCANNED) != 0UL)
    {
        system_sim_update(ID_SNS_TEMPERATURE, &sensor_data);
    }
    if ((events & EV_SNS_WATER_LEVEL_SCANNED) != 0UL)
    {
        system_sim_update(ID_SNS_TANK_WATER, &sensor_data);
    }
    if ((events & EV_SNS_SOLUTION_LEVEL_SCANNED) != 0UL)
    {
        system_sim_update(ID_SNS_TANK_SOLUTION, &sensor_data);
    }

    if ((events & EV_SNS_PH_SCANNED) == 0UL)
    {
        return;
    }

    if (!sensor_data.raw_valid[ID_SNS_PH])
    {
        return;
    }

    raw = sensor_data.raw[ID_SNS_PH];

    /* Conversion de la lectura ADC a pH simulado, en centesimas. */
    ph_x100 = system_ph_convert_raw_to_x100(raw);

    if ((ph_x100 >= SYSTEM_PH_MIN_VALID_X100) &&
        (ph_x100 <= SYSTEM_PH_MAX_VALID_X100))
    {
        status = "VALIDA";
    }
    else
    {
        status = "NO VALIDA";
    }

    /*
     * Tension estimada en mV para facilitar la comprobacion electrica.
     * Se asume VDDA = 3.300 V.
     */
    voltage_mV = (3300UL * (uint32_t)raw + 2047UL) / 4095UL;

    now = HAL_GetTick();

    if (first_sensor_log ||
        ((now - last_sensor_log_tick) >= SYSTEM_SENSOR_LOG_PERIOD_MS))
    {
        LOGGER_INFO("Sonda pH PA0: ADC=%u | Vin=%u.%03u V | pH simulado=%u.%02u | %s",
                    (unsigned int)raw,
                    (unsigned int)(voltage_mV / 1000UL),
                    (unsigned int)(voltage_mV % 1000UL),
                    (unsigned int)(ph_x100 / 100U),
                    (unsigned int)(ph_x100 % 100U),
                    status);

        last_sensor_log_tick = now;
        first_sensor_log = 0U;
    }
}
