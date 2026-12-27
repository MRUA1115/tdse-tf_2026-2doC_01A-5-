/*
 * task_comm_interface.c
 *
 * Cola de avisos y ultimo estado publicado para task_comm.
 */

/********************** inclusions *******************************************/
/* Project includes */
#include "main.h"

/* Demo includes */
#include "logger.h"

/* Application & Tasks includes */
#include "board.h"
#include "app.h"
#include "task_comm_attribute.h"
#include "task_comm_interface.h"

/********************** macros and definitions *******************************/
#define QUEUE_LENGTH	(8ul)

typedef struct
{
	uint32_t		head;
	uint32_t		tail;
	uint32_t		count;
	task_comm_ev_t	queue[QUEUE_LENGTH];
} event_task_comm_queue_t;

/********************** internal data declaration ****************************/

/********************** internal functions declaration ***********************/

/********************** internal data definition *****************************/
static event_task_comm_queue_t event_task_comm_queue;

/********************** external data declaration ****************************/

/********************** external functions definition ************************/
void init_event_task_comm(void)
{
	uint32_t i;

	event_task_comm_queue.head = 0;
	event_task_comm_queue.tail = 0;
	event_task_comm_queue.count = 0;

	for (i = 0; i < QUEUE_LENGTH; i++)
		event_task_comm_queue.queue[i] = EV_COMM_IDLE;
}

bool put_event_task_comm(task_comm_ev_t event)
{
	if (QUEUE_LENGTH <= event_task_comm_queue.count)
		return false;	/* cola llena: se descarta el aviso */

	event_task_comm_queue.count++;
	event_task_comm_queue.queue[event_task_comm_queue.head++] = event;

	if (QUEUE_LENGTH == event_task_comm_queue.head)
		event_task_comm_queue.head = 0;

	return true;
}

task_comm_ev_t get_event_task_comm(void)
{
	task_comm_ev_t event;

	if (0 == event_task_comm_queue.count)
		return EV_COMM_IDLE;

	event_task_comm_queue.count--;
	event = event_task_comm_queue.queue[event_task_comm_queue.tail];
	event_task_comm_queue.queue[event_task_comm_queue.tail++] = EV_COMM_IDLE;

	if (QUEUE_LENGTH == event_task_comm_queue.tail)
		event_task_comm_queue.tail = 0;

	return event;
}

bool any_event_task_comm(void)
{
	return (0 < event_task_comm_queue.count);
}

void put_status_task_comm(task_system_st_t mode, const system_measures_t *p_measures)
{
	uint32_t i;

	if (NULL == p_measures)
		return;

	task_comm_dta.mode = mode;

	for (i = 0; i < (uint32_t)ID_SNS_QTY; i++)
	{
		task_comm_dta.measures.value[i] = p_measures->value[i];
		task_comm_dta.measures.valid[i] = p_measures->valid[i];
	}

	task_comm_dta.status_valid = true;
	task_comm_dta.status_pending = true;
}

/********************** end of file ******************************************/
