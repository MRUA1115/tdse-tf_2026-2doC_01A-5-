/*
 * task_system_attribute.h
 *
 * Datos de task_system: modo de operacion, entradas de usuario (DIPs y
 * pulsador SET_UP), mediciones en unidades fisicas y estado de los tanques.
 */

#ifndef TASK_SYSTEM_ATTRIBUTE_H_
#define TASK_SYSTEM_ATTRIBUTE_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/
#include <stdbool.h>
#include <stdint.h>

#include "task_sensor_attribute.h"
#include "task_actuator_attribute.h"

/********************** macros ***********************************************/
/* Nivel minimo de tanque [%] por defecto (despues se edita en SET_UP), e
 * histeresis para salir de FALLA.
 * PROVISORIO hasta definir el sensor de nivel y la geometria del tanque. */
#define SYS_TANK_LEVEL_MIN_PCT		(10l)
#define SYS_TANK_LEVEL_HYST_PCT		(5l)

/* Geometria de los tanques para pasar del eco del ultrasonido a nivel [%].
 * PROVISORIO: medir con cada tanque montado. Distancia del sensor a la
 * superficie del liquido con el tanque vacio y con el tanque lleno [mm]. */
#define SYS_TANK_WATER_EMPTY_MM		(300l)
#define SYS_TANK_WATER_FULL_MM		(50l)
#define SYS_TANK_SOL_EMPTY_MM		(300l)
#define SYS_TANK_SOL_FULL_MM		(50l)

/* Capacidad de cada tanque [ml] y caudal de cada valvula [ml/s].
 * PROVISORIO: medir con los tanques y las valvulas reales. Con los sensores
 * reales la dosis se mide con el ultrasonido (baja del nivel); con la
 * simulacion se entrega por tiempo (volumen / caudal). */
#define SYS_TANK_WATER_CAPACITY_ML	(5000l)
#define SYS_TANK_SOL_CAPACITY_ML	(1000l)
#define SYS_VALVE_WATER_FLOW_ML_S	(20l)
#define SYS_VALVE_SOL_FLOW_ML_S		(5l)

/* Dosis: si a los SYS_DOSE_NO_FLOW_MS el nivel no bajo, la valvula no abre
 * (FALLA). Tope de tiempo = SYS_DOSE_TIMEOUT_FACTOR x tiempo esperado. */
#define SYS_DOSE_NO_FLOW_MS			(5000ul)
#define SYS_DOSE_TIMEOUT_FACTOR		(3ul)

/* Control AUTOMATICO. PROVISORIO hasta probar con las plantas. */
#define SYS_FAN_HYST_X10			(10l)		/* ventilador: 1,0 C */
#define SYS_LAMP_HYST_PCT			(5l)		/* lampara: 5 % */
#define SYS_AUTO_SOAK_MS			(60000ul)	/* espera tras regar antes de volver a medir */
#define SYS_PH_MIX_MS				(30000ul)	/* espera de mezcla tras dosificar */
#define SYS_PH_DOSE_MAX				(3ul)		/* dosis seguidas antes de la alarma */
#define SYS_PH_VALID_MIN			(1l)		/* fuera de 0,01..13,99: falla de sensor */
#define SYS_PH_VALID_MAX			(1399l)

/********************** typedef **********************************************/
/* Events to excite Task System (los genera task_input) */
typedef enum task_system_ev {EV_SYS_IDLE,
							 EV_SYS_DIP_POWER_ON,
							 EV_SYS_DIP_POWER_OFF,
							 EV_SYS_DIP_AUTO,
							 EV_SYS_DIP_MANUAL,
							 EV_SYS_SETUP_ON,
							 EV_SYS_SETUP_OFF,
							 EV_SYS_NEXT,
							 EV_SYS_OK,
							 EV_SYS_BACK} task_system_ev_t;

/* State of Task System = modo de operacion (Propuesta, Tabla 2) */
typedef enum task_system_st {ST_SYS_OFF,
							 ST_SYS_SETUP,
							 ST_SYS_FAULT,
							 ST_SYS_MANUAL,
							 ST_SYS_AUTO,
							 ST_SYS_QTY} task_system_st_t;

/* Estados de los menus de MANUAL y SET_UP (mismo esquema que el TP3):
 *   ST_SYS_MAIN    pantalla principal del modo
 *   ST_SYS_MENU_1  elegir actuador (MANUAL) o parametro (SET_UP)
 *   ST_SYS_MENU_2  elegir ON/OFF o volumen (MANUAL) o editar valor (SET_UP)
 *   ST_SYS_MENU_3  dosis en curso (MANUAL)
 *   ST_SYS_MESSAGE aviso temporal y vuelta al menu anterior */
typedef enum task_system_menu_st {ST_SYS_MAIN,
								  ST_SYS_MENU_1,
								  ST_SYS_MENU_2,
								  ST_SYS_MENU_3,
								  ST_SYS_MESSAGE} task_system_menu_st_t;

/* Estados de una dosis (riego o solucion), en MANUAL y en AUTOMATICO */
typedef enum task_system_dose_st {ST_SYS_DOSE_IDLE,
								  ST_SYS_DOSE_OPEN,
								  ST_SYS_DOSE_DONE,
								  ST_SYS_DOSE_FAULT} task_system_dose_st_t;

/* Estados del control AUTOMATICO */
typedef enum task_system_auto_st {ST_SYS_AUTO_IDLE,
								  ST_SYS_AUTO_WATERING,
								  ST_SYS_AUTO_SOAKING,
								  ST_SYS_AUTO_DOSING,
								  ST_SYS_AUTO_MIXING,
								  ST_SYS_AUTO_WAIT_PH} task_system_auto_st_t;

/* Parametros editables en SET_UP (Propuesta, requisito 4.5) */
typedef enum task_system_param {ID_PARAM_HUMIDITY_MIN,
								ID_PARAM_TEMPERATURE_MAX,
								ID_PARAM_LIGHT_MIN,
								ID_PARAM_PH_MAX,
								ID_PARAM_TANK_WATER_MIN,
								ID_PARAM_TANK_SOLUTION_MIN,
								ID_PARAM_DOSE_WATER,
								ID_PARAM_DOSE_SOLUTION,
								ID_PARAM_QTY} task_system_param_t;

/* Configuracion (se guardara en Flash con CRC). Mismas unidades que las
 * mediciones: humedad, luz y niveles en %, temperatura en decimas de C,
 * pH en centesimas y dosis en ml. */
typedef struct
{
	int32_t	value[ID_PARAM_QTY];
} system_config_t;

/* Menus de MANUAL y SET_UP, dosis manual y LCD */
typedef struct
{
	task_system_menu_st_t	state;
	task_system_menu_st_t	state_return;	/* a donde vuelve ST_SYS_MESSAGE */
	uint32_t				inx_item;		/* actuador o parametro elegido */
	int32_t					memory;			/* valor en edicion */
	uint32_t				tick;			/* duracion del aviso o de la dosis */
	char					message[2][17];
	uint32_t				display_tick;
	uint32_t				display_page;	/* pagina de mediciones rotativa */
	bool					display_dirty;
} system_menu_t;

typedef struct
{
	task_system_dose_st_t	state;
	task_actuator_id_t		valve;
	int32_t					volume_ml;		/* pedido */
	int32_t					level_start;	/* nivel del tanque al abrir [%] */
	uint32_t				tick;			/* ms con la valvula abierta */
	uint32_t				tick_max;		/* tiempo esperado (por caudal) */
} system_dose_t;

typedef struct
{
	task_system_auto_st_t	state;
	uint32_t				tick;
	uint32_t				dose_count;		/* dosis de solucion seguidas */
	uint32_t				humidity_count;	/* muestra de humedad usada en el ultimo riego */
	uint32_t				ph_count;		/* muestra de pH al terminar la mezcla */
	bool					ph_alarm;		/* limite de dosis alcanzado */
	bool					ph_sensor_fault;
} system_auto_t;

/* Calibracion lineal de un canal analogico: raw [cuentas ADC] -> valor escalado.
 * eng_min puede ser mayor que eng_max (sensor de respuesta inversa). */
typedef struct
{
	uint16_t	raw_min;
	uint16_t	raw_max;
	int32_t		eng_min;
	int32_t		eng_max;
} sensor_calibration_t;

/* Mediciones en unidades fisicas, en enteros escalados (sin float):
 *   ID_SNS_HUMIDITY       -> %            (0..100)       DHT22
 *   ID_SNS_TEMPERATURE    -> decimas de C (245 = 24,5 C) DHT22
 *   ID_SNS_PH             -> centesimas   (680 = 6,80)
 *   ID_SNS_LIGHT          -> %            (0..100)
 *   ID_SNS_TANK_WATER     -> %            (0..100)       ultrasonido
 *   ID_SNS_TANK_SOLUTION  -> %            (0..100)       ultrasonido */
typedef struct
{
	int32_t	value[ID_SNS_QTY];
	bool	valid[ID_SNS_QTY];
} system_measures_t;

/* Entradas de usuario que definen el modo */
typedef struct
{
	bool	power_on;		/* DIP ON/OFF */
	bool	auto_mode;		/* DIP MAN/AUTO */
	bool	setup_latched;	/* pulsador SET_UP enclavado */
} system_inputs_t;

typedef struct
{
	uint32_t			tick;
	task_system_st_t	state;
	task_system_ev_t	event;
	bool				flag;
	system_inputs_t		inputs;
	system_measures_t	measures;
	bool				tank_water_low;
	bool				tank_solution_low;
	system_config_t		config;
	bool				config_changed;	/* algun valor confirmado en SET_UP */
	system_menu_t		menu;
	system_dose_t		dose;
	system_auto_t		control;
	bool				valve_fault;	/* valvula que no entrega: FALLA hasta apagar */
	uint32_t			measure_count[ID_SNS_QTY];	/* muestras nuevas recibidas */
} task_system_dta_t;

/********************** external data declaration ****************************/
extern task_system_dta_t task_system_dta;

/********************** external functions declaration ***********************/

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* TASK_SYSTEM_ATTRIBUTE_H_ */

/********************** end of file ******************************************/
