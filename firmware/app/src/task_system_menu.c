/*
 * task_system_menu.c
 *
 * Menus de MANUAL y SET_UP en el LCD 16x2, navegables con NEXT, OK y BACK
 * (mismo esquema MAIN / MENU_1 / MENU_2 / MENU_3 del TP3, Actividad 04).
 *
 *   MANUAL: NEXT recorre valvula de agua, valvula de solucion, ventilador y
 *           lampara. OK entra al submenu: ON/OFF para ventilador y lampara,
 *           volumen para las valvulas. OK confirma y BACK sube un nivel.
 *   SET_UP: NEXT recorre los parametros, OK entra a editar, NEXT cambia el
 *           valor, OK lo confirma y BACK lo descarta.
 *
 * Tambien arma la pantalla principal de cada modo y la refresca solo cuando
 * cambia, para no ocupar el bus I2C de mas.
 */

/********************** inclusions *******************************************/
/* Project includes */
#include "main.h"

/* Demo includes */
#include "logger.h"
#include "dwt.h"

/* Application & Tasks includes */
#include <stdio.h>
#include <string.h>

#include "board.h"
#include "app.h"
#include "task_system_attribute.h"
#include "task_system_interface.h"
#include "task_system_menu.h"
#include "task_system_dose.h"
#include "task_system_auto.h"
#include "task_actuator_attribute.h"
#include "task_actuator_interface.h"
#include "task_display_attribute.h"
#include "task_display_interface.h"

/********************** macros and definitions *******************************/
#define DEL_MENU_MIN			(0ul)
#define DEL_MENU_MESSAGE		(1500ul)	/* aviso temporal [ms] */
#define DEL_MENU_DISPLAY		(250ul)		/* refresco del LCD [ms] */
#define DEL_MENU_PAGE			(2000ul)	/* cambio de pagina de mediciones [ms] */

#define MENU_PAGE_QTY			(4ul)

/* Actuadores del menu MANUAL (los cuatro primeros de task_actuator) */
#define MENU_MANUAL_QTY			(4ul)

/* Volumen pedido en MANUAL [ml] */
#define MENU_VOLUME_MIN			(50l)
#define MENU_VOLUME_MAX			(1000l)
#define MENU_VOLUME_STEP		(50l)

/* Formato de cada parametro en el LCD */
typedef enum {FMT_PCT, FMT_TEMP, FMT_PH, FMT_ML} param_fmt_t;

typedef struct
{
	const char		*name;		/* hasta 15 caracteres */
	int32_t			min;
	int32_t			max;
	int32_t			step;
	int32_t			def;
	param_fmt_t		fmt;
} param_cfg_t;

/********************** internal data declaration ****************************/
/* Mismo orden que task_system_param_t. Rangos y valores por defecto
 * PROVISORIOS hasta probar con las plantas. */
static const param_cfg_t param_cfg_list[ID_PARAM_QTY] =
{
	{"Humedad min",		  0,  100,  5,  40, FMT_PCT },
	{"Temp. maxima",	100,  400, 10, 300, FMT_TEMP},	/* 10,0 a 40,0 C */
	{"Luz minima",		  0,  100,  5,  30, FMT_PCT },
	{"pH maximo",		500,  800, 10, 700, FMT_PH  },	/* 5,00 a 8,00 */
	{"Nivel min agua",	  5,   50,  5, SYS_TANK_LEVEL_MIN_PCT, FMT_PCT},
	{"Nivel min sol.",	  5,   50,  5, SYS_TANK_LEVEL_MIN_PCT, FMT_PCT},
	{"Dosis agua",		 50, 1000, 50, 200, FMT_ML  },
	{"Dosis sol.",		 10,  200, 10,  50, FMT_ML  }
};

static const char *p_manual_name[MENU_MANUAL_QTY] =
{
	"Valvula agua", "Valvula sol.", "Ventilador", "Lampara"
};

static const char *p_mode_line[ST_SYS_QTY] =
{
	"MODO: APAGADO", "MODO: SET_UP", "MODO: FALLA", "MODO: MANUAL", "MODO: AUTOMATICO"
};

/* Ultimo contenido enviado a task_display */
static char display_last[2][17];

/********************** internal functions declaration ***********************/
static void menu_manual_statechart(task_system_ev_t event);
static void menu_setup_statechart(task_system_ev_t event);
static void menu_message(const char *line0, const char *line1);
static bool menu_setup_valid(task_system_param_t param, int32_t value);
static void menu_format_value(char *buf, uint32_t size, task_system_param_t param, int32_t value);
static void menu_format_measures(char *buf, uint32_t size, uint32_t page);
static void menu_build_display(char line[2][17]);
static void menu_refresh_display(void);

/********************** internal data definition *****************************/

/********************** external data declaration ****************************/

/********************** external functions definition ************************/
void task_system_config_default(system_config_t *p_config)
{
	uint32_t i;

	for (i = 0; i < (uint32_t)ID_PARAM_QTY; i++)
		p_config->value[i] = param_cfg_list[i].def;
}

/* Valores dentro de rango y dosis compatibles con los niveles minimos */
bool task_system_config_check(const system_config_t *p_config)
{
	const int32_t *p_value = p_config->value;
	uint32_t i;

	for (i = 0; i < (uint32_t)ID_PARAM_QTY; i++)
	{
		if ((param_cfg_list[i].min > p_value[i]) || (param_cfg_list[i].max < p_value[i]))
			return false;
	}

	return ((p_value[ID_PARAM_DOSE_WATER] <=
			 (p_value[ID_PARAM_TANK_WATER_MIN] * SYS_TANK_WATER_CAPACITY_ML) / 100l) &&
			(p_value[ID_PARAM_DOSE_SOLUTION] <=
			 (p_value[ID_PARAM_TANK_SOLUTION_MIN] * SYS_TANK_SOL_CAPACITY_ML) / 100l));
}

/* Vuelve a la pantalla principal (al cambiar de modo) */
void task_system_menu_reset(void)
{
	system_menu_t *p_menu = &task_system_dta.menu;

	p_menu->state = ST_SYS_MAIN;
	p_menu->state_return = ST_SYS_MAIN;
	p_menu->inx_item = 0;
	p_menu->memory = 0;
	p_menu->tick = DEL_MENU_MIN;
	p_menu->display_page = 0;
	p_menu->display_dirty = true;
}

/* Botones NEXT/OK/BACK: solo actuan en MANUAL y SET_UP */
void task_system_menu_event(task_system_ev_t event)
{
	switch (task_system_dta.state)
	{
		case ST_SYS_MANUAL:	menu_manual_statechart(event);	break;
		case ST_SYS_SETUP:	menu_setup_statechart(event);	break;
		default:											break;
	}

	task_system_dta.menu.display_dirty = true;
}

/* Cada 1 ms: avisos temporales, dosis en curso y refresco del LCD */
void task_system_menu_update(void)
{
	system_menu_t *p_menu = &task_system_dta.menu;

	switch (p_menu->state)
	{
		case ST_SYS_MESSAGE:

			p_menu->tick--;
			if (DEL_MENU_MIN == p_menu->tick)
			{
				p_menu->state = p_menu->state_return;
				p_menu->display_dirty = true;
			}

			break;

		case ST_SYS_MENU_3:

			/* Dosis manual en curso (task_system_dose). Si falla la valvula
			 * task_system pasa a FALLA y el menu vuelve a la pantalla principal */
			if (ST_SYS_DOSE_DONE == task_system_dta.dose.state)
			{
				task_system_dose_clear();
				menu_message("Dosis completa", "");
				p_menu->state_return = ST_SYS_MENU_1;
			}

			break;

		default:
			break;
	}

	/* Pagina de mediciones rotativa */
	p_menu->display_tick++;
	if (0ul == (p_menu->display_tick % DEL_MENU_PAGE))
		p_menu->display_page++;

	if ((true == p_menu->display_dirty) || (0ul == (p_menu->display_tick % DEL_MENU_DISPLAY)))
	{
		p_menu->display_dirty = false;
		menu_refresh_display();
	}
}

/********************** internal functions definition ************************/
static void menu_manual_statechart(task_system_ev_t event)
{
	system_menu_t *p_menu = &task_system_dta.menu;
	task_actuator_id_t id;
	int32_t available;

	switch (p_menu->state)
	{
		case ST_SYS_MAIN:

			if (EV_SYS_OK == event)
			{
				p_menu->inx_item = 0;
				p_menu->state = ST_SYS_MENU_1;
			}

			break;

		case ST_SYS_MENU_1:

			if (EV_SYS_NEXT == event)
			{
				p_menu->inx_item = (p_menu->inx_item + 1) % MENU_MANUAL_QTY;
			}
			else if (EV_SYS_OK == event)
			{
				id = (task_actuator_id_t)p_menu->inx_item;
				if ((ID_FAN == id) || (ID_LAMP == id))
					p_menu->memory = (true == is_on_task_actuator(id)) ? 1 : 0;
				else
					p_menu->memory = task_system_dta.config.value[(ID_VALVE_WATER == id) ?
									 ID_PARAM_DOSE_WATER : ID_PARAM_DOSE_SOLUTION];
				p_menu->state = ST_SYS_MENU_2;
			}
			else if (EV_SYS_BACK == event)
			{
				p_menu->state = ST_SYS_MAIN;
			}

			break;

		case ST_SYS_MENU_2:

			id = (task_actuator_id_t)p_menu->inx_item;

			if (EV_SYS_NEXT == event)
			{
				if ((ID_FAN == id) || (ID_LAMP == id))
				{
					p_menu->memory = (0 == p_menu->memory) ? 1 : 0;
				}
				else
				{
					p_menu->memory += MENU_VOLUME_STEP;
					if (MENU_VOLUME_MAX < p_menu->memory)
						p_menu->memory = MENU_VOLUME_MIN;
				}
			}
			else if (EV_SYS_OK == event)
			{
				if ((ID_FAN == id) || (ID_LAMP == id))
				{
					put_event_task_actuator((0 != p_menu->memory) ? EV_ACT_ON : EV_ACT_OFF, id);
					LOGGER_INFO("task_system: %s %s", p_manual_name[id], (0 != p_menu->memory) ? "ON" : "OFF");
					p_menu->state = ST_SYS_MENU_1;
				}
				else
				{
					/* Requisito 4.4: no pedir mas de lo que hay en el tanque */
					available = task_system_dose_available_ml(id);
					if (p_menu->memory > available)
					{
						LOGGER_INFO("task_system: %s sin stock (pedido %ld ml, hay %ld ml)",
									p_manual_name[id], p_menu->memory, available);
						menu_message("Sin stock", "en el tanque");
						p_menu->state_return = ST_SYS_MENU_2;
					}
					else if (true == task_system_dose_start(id, p_menu->memory))
					{
						p_menu->state = ST_SYS_MENU_3;
					}
					else
					{
						menu_message("Sin lectura", "del tanque");
						p_menu->state_return = ST_SYS_MENU_2;
					}
				}
			}
			else if (EV_SYS_BACK == event)
			{
				p_menu->state = ST_SYS_MENU_1;
			}

			break;

		case ST_SYS_MENU_3:

			/* BACK corta la dosis */
			if (EV_SYS_BACK == event)
			{
				task_system_dose_stop();
				LOGGER_INFO("task_system: dosis manual cancelada");
				menu_message("Dosis cancelada", "");
				p_menu->state_return = ST_SYS_MENU_1;
			}

			break;

		case ST_SYS_MESSAGE:
		default:
			break;
	}
}

static void menu_setup_statechart(task_system_ev_t event)
{
	system_menu_t *p_menu = &task_system_dta.menu;
	const param_cfg_t *p_param;

	switch (p_menu->state)
	{
		case ST_SYS_MAIN:

			if (EV_SYS_OK == event)
			{
				p_menu->inx_item = 0;
				p_menu->state = ST_SYS_MENU_1;
			}

			break;

		case ST_SYS_MENU_1:

			if (EV_SYS_NEXT == event)
			{
				p_menu->inx_item = (p_menu->inx_item + 1) % (uint32_t)ID_PARAM_QTY;
			}
			else if (EV_SYS_OK == event)
			{
				p_menu->memory = task_system_dta.config.value[p_menu->inx_item];
				p_menu->state = ST_SYS_MENU_2;
			}
			else if (EV_SYS_BACK == event)
			{
				p_menu->state = ST_SYS_MAIN;
			}

			break;

		case ST_SYS_MENU_2:

			p_param = &param_cfg_list[p_menu->inx_item];

			if (EV_SYS_NEXT == event)
			{
				p_menu->memory += p_param->step;
				if (p_param->max < p_menu->memory)
					p_menu->memory = p_param->min;
			}
			else if (EV_SYS_OK == event)
			{
				/* Requisito 4.6: dosis <= volumen del nivel minimo del tanque */
				if (false == menu_setup_valid((task_system_param_t)p_menu->inx_item, p_menu->memory))
				{
					LOGGER_INFO("task_system: %s = %ld rechazado", p_param->name, p_menu->memory);
					menu_message("Valor rechazado", "Dosis>nivel min");
					p_menu->state_return = ST_SYS_MENU_2;
				}
				else
				{
					if (task_system_dta.config.value[p_menu->inx_item] != p_menu->memory)
					{
						task_system_dta.config.value[p_menu->inx_item] = p_menu->memory;
						task_system_dta.config_changed = true;
					}
					LOGGER_INFO("task_system: %s = %ld confirmado", p_param->name, p_menu->memory);
					menu_message("Confirmado", "");
					p_menu->state_return = ST_SYS_MENU_1;
				}
			}
			else if (EV_SYS_BACK == event)
			{
				/* Descarta el valor en edicion */
				p_menu->state = ST_SYS_MENU_1;
			}

			break;

		case ST_SYS_MESSAGE:
		default:
			break;
	}
}

static void menu_message(const char *line0, const char *line1)
{
	system_menu_t *p_menu = &task_system_dta.menu;

	snprintf(p_menu->message[0], sizeof(p_menu->message[0]), "%s", line0);
	snprintf(p_menu->message[1], sizeof(p_menu->message[1]), "%s", line1);
	p_menu->tick = DEL_MENU_MESSAGE;
	p_menu->state = ST_SYS_MESSAGE;
}

/* Volumen de dosis permitido: hasta el volumen del nivel minimo del tanque */
static bool menu_setup_valid(task_system_param_t param, int32_t value)
{
	const int32_t *p_value = task_system_dta.config.value;
	int32_t dose_water = p_value[ID_PARAM_DOSE_WATER];
	int32_t dose_sol = p_value[ID_PARAM_DOSE_SOLUTION];
	int32_t min_water = p_value[ID_PARAM_TANK_WATER_MIN];
	int32_t min_sol = p_value[ID_PARAM_TANK_SOLUTION_MIN];

	switch (param)
	{
		case ID_PARAM_DOSE_WATER:			dose_water = value;	break;
		case ID_PARAM_DOSE_SOLUTION:		dose_sol = value;	break;
		case ID_PARAM_TANK_WATER_MIN:		min_water = value;	break;
		case ID_PARAM_TANK_SOLUTION_MIN:	min_sol = value;	break;
		default:												return true;
	}

	return ((dose_water <= (min_water * SYS_TANK_WATER_CAPACITY_ML) / 100l) &&
			(dose_sol <= (min_sol * SYS_TANK_SOL_CAPACITY_ML) / 100l));
}

static void menu_format_value(char *buf, uint32_t size, task_system_param_t param, int32_t value)
{
	switch (param_cfg_list[param].fmt)
	{
		case FMT_TEMP:	snprintf(buf, size, "%ld.%ld C", value / 10l, value % 10l);		break;
		case FMT_PH:	snprintf(buf, size, "%ld.%02ld", value / 100l, value % 100l);	break;
		case FMT_ML:	snprintf(buf, size, "%ld ml", value);							break;
		case FMT_PCT:
		default:		snprintf(buf, size, "%ld %%", value);							break;
	}
}

/* Paginas de mediciones; "--" si todavia no hay lectura valida */
static void menu_format_measures(char *buf, uint32_t size, uint32_t page)
{
	const system_measures_t *p_m = &task_system_dta.measures;
	int32_t t = p_m->value[ID_SNS_TEMPERATURE];
	char a[16];
	char b[16];

	switch (page % MENU_PAGE_QTY)
	{
		case 0:
			if (p_m->valid[ID_SNS_HUMIDITY])	snprintf(a, sizeof(a), "%ld%%", p_m->value[ID_SNS_HUMIDITY]);
			else								snprintf(a, sizeof(a), "--");
			if (p_m->valid[ID_SNS_TEMPERATURE])	snprintf(b, sizeof(b), "%s%ld.%ldC", (t < 0) ? "-" : "",
														 ((t < 0) ? -t : t) / 10l, ((t < 0) ? -t : t) % 10l);
			else								snprintf(b, sizeof(b), "--");
			snprintf(buf, size, "H:%s T:%s", a, b);
			break;

		case 1:
			if (p_m->valid[ID_SNS_PH])		snprintf(a, sizeof(a), "%ld.%02ld",
													 p_m->value[ID_SNS_PH] / 100l, p_m->value[ID_SNS_PH] % 100l);
			else							snprintf(a, sizeof(a), "--");
			if (p_m->valid[ID_SNS_LIGHT])	snprintf(b, sizeof(b), "%ld%%", p_m->value[ID_SNS_LIGHT]);
			else							snprintf(b, sizeof(b), "--");
			snprintf(buf, size, "pH:%s L:%s", a, b);
			break;

		case 2:
			if (p_m->valid[ID_SNS_TANK_WATER])	snprintf(buf, size, "Tanque agua:%u%%", (unsigned)(uint8_t)p_m->value[ID_SNS_TANK_WATER]);
			else								snprintf(buf, size, "Tanque agua:--");
			break;

		default:
			if (p_m->valid[ID_SNS_TANK_SOLUTION])	snprintf(buf, size, "Tanque sol.:%u%%", (unsigned)(uint8_t)p_m->value[ID_SNS_TANK_SOLUTION]);
			else									snprintf(buf, size, "Tanque sol.:--");
			break;
	}
}

static void menu_build_display(char line[2][17])
{
	const task_system_dta_t *p_dta = &task_system_dta;
	const system_menu_t *p_menu = &p_dta->menu;
	task_actuator_id_t id = (task_actuator_id_t)p_menu->inx_item;
	char value[12];

	line[0][0] = '\0';
	line[1][0] = '\0';

	if (ST_SYS_MESSAGE == p_menu->state)
	{
		snprintf(line[0], 17, "%s", p_menu->message[0]);
		snprintf(line[1], 17, "%s", p_menu->message[1]);
		return;
	}

	if ((ST_SYS_MANUAL == p_dta->state) && (ST_SYS_MAIN != p_menu->state))
	{
		switch (p_menu->state)
		{
			case ST_SYS_MENU_1:
				snprintf(line[0], 17, ">%s", p_manual_name[id]);
				snprintf(line[1], 17, " Estado: %s", (true == is_on_task_actuator(id)) ? "ON" : "OFF");
				break;

			case ST_SYS_MENU_2:
				snprintf(line[0], 17, "%s", p_manual_name[id]);
				if ((ID_FAN == id) || (ID_LAMP == id))
					snprintf(line[1], 17, ">%s", (0 != p_menu->memory) ? "ON" : "OFF");
				else
					snprintf(line[1], 17, ">Volumen %ld ml", p_menu->memory);
				break;

			case ST_SYS_MENU_3:
			default:
				snprintf(line[0], 17, "%s", (ID_VALVE_WATER == p_dta->dose.valve) ? "Regando..." : "Dosificando...");
				snprintf(line[1], 17, "%ld/%ld ml", task_system_dose_delivered_ml(), p_dta->dose.volume_ml);
				break;
		}
		return;
	}

	if ((ST_SYS_SETUP == p_dta->state) && (ST_SYS_MAIN != p_menu->state))
	{
		if (ST_SYS_MENU_1 == p_menu->state)
		{
			menu_format_value(value, sizeof(value), (task_system_param_t)p_menu->inx_item,
							  p_dta->config.value[p_menu->inx_item]);
			snprintf(line[0], 17, ">%s", param_cfg_list[p_menu->inx_item].name);
			snprintf(line[1], 17, " %s", value);
		}
		else
		{
			menu_format_value(value, sizeof(value), (task_system_param_t)p_menu->inx_item, p_menu->memory);
			snprintf(line[0], 17, "%s", param_cfg_list[p_menu->inx_item].name);
			snprintf(line[1], 17, ">%s", value);
		}
		return;
	}

	/* Pantalla principal del modo */
	snprintf(line[0], 17, "%s", p_mode_line[p_dta->state]);

	switch (p_dta->state)
	{
		case ST_SYS_MANUAL:
		case ST_SYS_SETUP:
			snprintf(line[1], 17, "OK=Ingresar menu");
			break;

		case ST_SYS_FAULT:
		{
			/* Causas activas, alternando cada DEL_MENU_PAGE */
			const char *p_cause[3];
			uint32_t qty = 0;

			if (true == p_dta->valve_fault)			p_cause[qty++] = "Falla valvula";
			if (true == p_dta->tank_water_low)		p_cause[qty++] = "Rellenar agua";
			if (true == p_dta->tank_solution_low)	p_cause[qty++] = "Rellenar sol.";

			if (0ul != qty)
				snprintf(line[1], 17, "%s", p_cause[p_menu->display_page % qty]);
			break;
		}

		case ST_SYS_AUTO:
		{
			/* Aviso del control (si hay) alternado con las mediciones */
			const char *p_status = task_system_auto_status();

			if ((NULL != p_status) && (0ul == (p_menu->display_page % 2ul)))
				snprintf(line[1], 17, "%s", p_status);
			else
				menu_format_measures(line[1], 17, p_menu->display_page / 2ul);
			break;
		}

		case ST_SYS_OFF:
		default:
			break;
	}
}

/* Rellena con espacios a 16 columnas y envia solo las lineas que cambiaron */
static void menu_refresh_display(void)
{
	char line[2][17];
	uint32_t row;
	uint32_t len;

	menu_build_display(line);

	for (row = 0; row < 2ul; row++)
	{
		len = (uint32_t)strlen(line[row]);
		while (len < 16ul)
			line[row][len++] = ' ';
		line[row][16] = '\0';

		if (0 != strcmp(line[row], display_last[row]))
		{
			memcpy(display_last[row], line[row], sizeof(display_last[row]));
			put_event_task_display(0, row, line[row]);
		}
	}
}

/********************** end of file ******************************************/
