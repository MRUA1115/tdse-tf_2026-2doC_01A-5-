#ifndef SENSOR_SIM_H_
#define SENSOR_SIM_H_

#include <stdbool.h>
#include <stdint.h>
#include "main.h"
#include "task_sensor_attribute.h"

/*
 * Modo de prueba: los sensores digitales se simulan con el potenciometro
 * conectado al MISMO pin asignado a cada sensor real:
 *
 *   Sensor simulado        Pin     Lectura          Rango simulado
 *   ID_SNS_HUMIDITY        PA6     ADC1_IN6         0 .. 100 %
 *   ID_SNS_TEMPERATURE     PA7     ADC1_IN7         -10 .. 50 C
 *   ID_SNS_TANK_WATER      PB10    digital (*)      alto = lleno, bajo = vacio
 *   ID_SNS_TANK_SOLUTION   PB11    digital (*)      alto = lleno, bajo = vacio
 *
 * (*) PB10 y PB11 no tienen canal ADC en el STM32F103: solo se lee si el
 *     cursor esta arriba (> ~2 V) o abajo (< ~1,2 V).
 *
 * El dato se entrega en el MISMO formato crudo que el sensor real (palabra
 * del DHT22 o ancho del eco en uS), asi la conversion de task_system y de
 * system.c se prueba igual que con los sensores reales.
 *
 * Mientras este activo, los drivers reales del DHT22 y del ultrasonido no se
 * usan (PA6 y PA7 quedan como entradas analogicas). ANTES de ponerlo en 0
 * para usar los sensores reales, desconectar el potenciometro de PA6/PA7:
 * el driver del DHT22 pone esos pines en bajo.
 */
#define SENSOR_SIMULATION_ENABLE    (1)

#ifdef __cplusplus
extern "C" {
#endif

/* Configura los pines de simulacion como entradas analogicas */
void sensor_sim_init(void);

/* true si el sensor es uno de los que se simulan (DHT22 o ultrasonido) */
bool sensor_sim_is_simulable(task_sensor_id_t sensor);

/* true si el sensor simulado se lee por ADC (PA6, PA7); false si es digital (PB10, PB11) */
bool sensor_sim_is_analog(task_sensor_id_t sensor);

/* Canal ADC del pin que simula al sensor (solo sensores analogicos) */
uint32_t sensor_sim_adc_channel(task_sensor_id_t sensor);

/* Dato crudo de un tanque simulado a partir del nivel digital de su pin */
uint16_t sensor_sim_digital_raw(task_sensor_id_t sensor);

/* Cuentas del ADC del potenciometro -> dato crudo con el formato del sensor real */
uint16_t sensor_sim_raw_from_adc(task_sensor_id_t sensor, uint16_t adc_raw);

#ifdef __cplusplus
}
#endif

#endif /* SENSOR_SIM_H_ */
