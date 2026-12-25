#include "main.h"
#include "sensor_driver.h"
#include "dht22.h"
#include "ultrasonic.h"
#include "sensor_sim.h"

/*
 * Driver de adquisicion de sensores: despacha cada task_sensor_id_t al driver
 * fisico que le corresponde. Solo adquiere; devuelve datos crudos:
 *
 *   ID_SNS_PH            ADC1_IN0 (PA0)  -> cuentas ADC 0..4095
 *   ID_SNS_LIGHT         ADC1_IN1 (PA1)  -> cuentas ADC 0..4095 (LDR)
 *   ID_SNS_HUMIDITY      DHT22 en PA6    -> humedad x10 (palabra del DHT22)
 *   ID_SNS_TEMPERATURE   DHT22 en PA7    -> temperatura x10, bit 15 = signo
 *   ID_SNS_TANK_WATER    HC-SR04 PB4/PB10 -> ancho del eco en uS
 *   ID_SNS_TANK_SOLUTION HC-SR04 PB5/PB11 -> ancho del eco en uS
 *
 * La conversion a unidades fisicas la realiza task_system, no el driver.
 *
 * ADC: conversion unica por polling no bloqueante del flag EOC (se elige el
 * canal antes de cada conversion). DHT22 y ultrasonido: input capture por
 * interrupcion, avanzados cada 1 mS desde sensor_driver_is_ready().
 *
 * Con SENSOR_SIMULATION_ENABLE (sensor_sim.h) los sensores digitales se
 * simulan con el potenciometro en su mismo pin (PA6, PA7 por ADC; PB10, PB11
 * en forma digital) y se entregan con el formato crudo del sensor real.
 */

extern ADC_HandleTypeDef hadc1;

typedef enum
{
    DRV_NONE = 0,
    DRV_ADC,
    DRV_DHT22,
    DRV_ULTRASONIC,
    DRV_SIM_DIGITAL     /* tanque simulado: lectura digital inmediata */
} sensor_driver_type_t;

typedef struct
{
    sensor_driver_type_t type;
    uint32_t param;     /* canal ADC, dht22_id_t o ultrasonic_id_t */
} sensor_driver_cfg_t;

static const sensor_driver_cfg_t sensor_driver_cfg[ID_SNS_QTY] =
{
    {DRV_DHT22,      (uint32_t)DHT22_ID_HUM},            /* ID_SNS_HUMIDITY      */
    {DRV_DHT22,      (uint32_t)DHT22_ID_TEMP},           /* ID_SNS_TEMPERATURE   */
    {DRV_ADC,        ADC_CHANNEL_0},                     /* ID_SNS_PH            */
    {DRV_ADC,        ADC_CHANNEL_1},                     /* ID_SNS_LIGHT         */
    {DRV_ULTRASONIC, (uint32_t)ULTRASONIC_ID_WATER},     /* ID_SNS_TANK_WATER    */
    {DRV_ULTRASONIC, (uint32_t)ULTRASONIC_ID_SOLUTION}   /* ID_SNS_TANK_SOLUTION */
};

static sensor_driver_type_t active_type = DRV_NONE;
static task_sensor_id_t active_sensor = ID_SNS_HUMIDITY;
static bool adc_conversion_pending = false;
static bool sim_conversion = false;     /* la conversion ADC en curso simula un sensor */

static bool sensor_driver_adc_start(uint32_t channel)
{
    ADC_ChannelConfTypeDef config = {0};

    config.Channel = channel;
    config.Rank = ADC_REGULAR_RANK_1;
    config.SamplingTime = ADC_SAMPLETIME_239CYCLES_5;

    if (HAL_ADC_ConfigChannel(&hadc1, &config) != HAL_OK)
    {
        return false;
    }

    if (HAL_ADC_Start(&hadc1) != HAL_OK)
    {
        return false;
    }

    adc_conversion_pending = true;
    return true;
}

bool sensor_driver_init(void)
{
    active_type = DRV_NONE;
    adc_conversion_pending = false;

#if (1 == SENSOR_SIMULATION_ENABLE)
    sensor_sim_init();
#else
    dht22_init();
    ultrasonic_init();
#endif

    /*
     * En STM32F1 la calibracion se ejecuta luego de MX_ADC1_Init()
     * y antes de iniciar conversiones.
     */
    if (HAL_ADCEx_Calibration_Start(&hadc1) != HAL_OK)
    {
        return false;
    }

    return true;
}

bool sensor_driver_start(task_sensor_id_t sensor)
{
    const sensor_driver_cfg_t *p_cfg;
    bool started = false;

    if (((uint32_t)sensor >= (uint32_t)ID_SNS_QTY) || (active_type != DRV_NONE))
    {
        return false;
    }

    p_cfg = &sensor_driver_cfg[sensor];
    sim_conversion = false;

#if (1 == SENSOR_SIMULATION_ENABLE)
    if (sensor_sim_is_simulable(sensor))
    {
        /* Cada sensor se simula en su propio pin (mapa de pines del proyecto) */
        if (sensor_sim_is_analog(sensor))
        {
            if (!sensor_driver_adc_start(sensor_sim_adc_channel(sensor)))
            {
                return false;
            }
            sim_conversion = true;
            active_type = DRV_ADC;
        }
        else
        {
            active_type = DRV_SIM_DIGITAL;
        }

        active_sensor = sensor;
        return true;
    }
#endif

    switch (p_cfg->type)
    {
        case DRV_ADC:
            started = sensor_driver_adc_start(p_cfg->param);
            break;

        case DRV_DHT22:
            /* Rechaza si no pasaron 2 s desde la ultima lectura de ese sensor */
            started = dht22_start((dht22_id_t)p_cfg->param);
            break;

        case DRV_ULTRASONIC:
            /* Rechaza si no pasaron 60 mS desde la ultima medicion */
            started = ultrasonic_start((ultrasonic_id_t)p_cfg->param);
            break;

        default:
            break;
    }

    if (started)
    {
        active_type = p_cfg->type;
        active_sensor = sensor;
    }

    return started;
}

bool sensor_driver_is_ready(void)
{
    switch (active_type)
    {
        case DRV_ADC:
            return adc_conversion_pending &&
                   (__HAL_ADC_GET_FLAG(&hadc1, ADC_FLAG_EOC) != RESET);

        case DRV_DHT22:
            return dht22_update();          /* true tambien ante error */

        case DRV_ULTRASONIC:
            return ultrasonic_update();     /* true tambien sin eco */

        case DRV_SIM_DIGITAL:
            return true;

        default:
            return false;
    }
}

bool sensor_driver_get_raw(uint16_t *raw)
{
    bool ok = false;

    if (raw == 0)
    {
        return false;
    }

    switch (active_type)
    {
        case DRV_ADC:
            if (adc_conversion_pending &&
                (__HAL_ADC_GET_FLAG(&hadc1, ADC_FLAG_EOC) != RESET))
            {
                *raw = (uint16_t)HAL_ADC_GetValue(&hadc1);
                if (sim_conversion)
                {
                    *raw = sensor_sim_raw_from_adc(active_sensor, *raw);
                }
                ok = true;
            }
            adc_conversion_pending = false;
            break;

        case DRV_DHT22:
            ok = dht22_get_raw((active_sensor == ID_SNS_HUMIDITY) ?
                               DHT22_WORD_HUMIDITY : DHT22_WORD_TEMPERATURE, raw);
            break;

        case DRV_ULTRASONIC:
            ok = ultrasonic_get_raw(raw);
            break;

#if (1 == SENSOR_SIMULATION_ENABLE)
        case DRV_SIM_DIGITAL:
            *raw = sensor_sim_digital_raw(active_sensor);
            ok = true;
            break;
#endif

        default:
            break;
    }

    active_type = DRV_NONE;     /* el driver queda libre para la proxima lectura */
    sim_conversion = false;
    return ok;
}

bool sensor_driver_convert(task_sensor_id_t sensor, uint16_t raw, float *value)
{
    /*
     * Se conserva la funcion de la interfaz original.
     * La conversion a unidades fisicas se realiza en task_system, no en el driver.
     */
    (void)sensor;
    (void)raw;
    (void)value;

    return false;
}
