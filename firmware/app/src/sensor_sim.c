#include "main.h"
#include "board.h"
#include "sensor_sim.h"

/*
 * Simulacion de sensores digitales con el potenciometro (ver sensor_sim.h).
 * Solo genera datos crudos; no convierte a unidades fisicas.
 */

/* Rango simulado de temperatura, en decimas de C */
#define SIM_TEMP_MIN_X10        (-100L)     /* -10,0 C */
#define SIM_TEMP_MAX_X10        (500L)      /*  50,0 C */

/* Rango simulado de distancia sensor -> liquido, en mm */
#define SIM_TANK_FAR_MM         (400L)      /* pin en bajo: tanque vacio */
#define SIM_TANK_NEAR_MM        (20L)       /* pin en alto: tanque lleno */

#define SIM_ADC_MAX             (4095L)

void sensor_sim_init(void)
{
    GPIO_InitTypeDef gpio = {0};

    /*
     * PA6 y PA7 (pines de los DHT22) pasan a entrada analogica mientras dure
     * la simulacion. PB10 y PB11 (ECHO de los ultrasonidos) quedan como
     * entradas digitales, tal como los configura MX_TIM2_Init().
     */
    gpio.Pin = DHT22_HUM_PIN | DHT22_TEMP_PIN;
    gpio.Mode = GPIO_MODE_ANALOG;
    HAL_GPIO_Init(DHT22_HUM_PORT, &gpio);
}

bool sensor_sim_is_simulable(task_sensor_id_t sensor)
{
    return (sensor == ID_SNS_HUMIDITY) ||
           (sensor == ID_SNS_TEMPERATURE) ||
           (sensor == ID_SNS_TANK_WATER) ||
           (sensor == ID_SNS_TANK_SOLUTION);
}

bool sensor_sim_is_analog(task_sensor_id_t sensor)
{
    return (sensor == ID_SNS_HUMIDITY) || (sensor == ID_SNS_TEMPERATURE);
}

uint32_t sensor_sim_adc_channel(task_sensor_id_t sensor)
{
    return (sensor == ID_SNS_TEMPERATURE) ? ADC_CHANNEL_7 : ADC_CHANNEL_6;  /* PA7 : PA6 */
}

uint16_t sensor_sim_digital_raw(task_sensor_id_t sensor)
{
    GPIO_PinState level;
    int32_t distance_mm;

    level = (sensor == ID_SNS_TANK_SOLUTION) ?
            HAL_GPIO_ReadPin(US_ECHO_SOLUTION_PORT, US_ECHO_SOLUTION_PIN) :
            HAL_GPIO_ReadPin(US_ECHO_WATER_PORT, US_ECHO_WATER_PIN);

    /* Alto: liquido cerca del sensor (tanque lleno). Bajo: lejos (vacio). */
    distance_mm = (level == GPIO_PIN_SET) ? SIM_TANK_NEAR_MM : SIM_TANK_FAR_MM;

    /* Ancho del eco en uS: eco = distancia [mm] * 2000 / 343 */
    return (uint16_t)((distance_mm * 2000L) / 343L);
}

uint16_t sensor_sim_raw_from_adc(task_sensor_id_t sensor, uint16_t adc_raw)
{
    int32_t adc = (int32_t)adc_raw;
    int32_t value;

    switch (sensor)
    {
        case ID_SNS_HUMIDITY:
            /* Palabra del DHT22: humedad x10, 0..1000 */
            return (uint16_t)((adc * 1000L + SIM_ADC_MAX / 2L) / SIM_ADC_MAX);

        case ID_SNS_TEMPERATURE:
            /* Palabra del DHT22: temperatura x10 con el bit 15 como signo */
            value = SIM_TEMP_MIN_X10 +
                    (adc * (SIM_TEMP_MAX_X10 - SIM_TEMP_MIN_X10) + SIM_ADC_MAX / 2L) / SIM_ADC_MAX;
            if (value < 0L)
            {
                return (uint16_t)(0x8000U | (uint16_t)(-value));
            }
            return (uint16_t)value;

        default:
            return adc_raw;
    }
}
