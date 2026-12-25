/*
 * task_system_interface.c
 *
 * Cola circular de eventos de task_system (esquema de los TP2 y TP3,
 * con control de cola llena por contador).
 */

/********************** inclusions *******************************************/
/* Project includes */
#include "main.h"

/* Demo includes */
#include "logger.h"

/* Application & Tasks includes */
#include "board.h"
#include "app.h"
#include "task_system_attribute.h"
#include "task_system_interface.h"

/********************** macros and definitions *******************************/
#define QUEUE_LENGTH	(16ul)

typedef struct
{
	uint32_t			head;
	uint32_t			tail;
	uint32_t			count;
	task_system_ev_t	queue[QUEUE_LENGTH];
} event_task_system_queue_t;

/********************** internal data declaration ****************************/

/********************** internal functions declaration ***********************/

/********************** internal data definition *****************************/
static event_task_system_queue_t event_task_system_queue;

/********************** external data declaration ****************************/

/********************** external functions definition ************************/
void init_event_task_system(void)
{
	uint32_t i;

	event_task_system_queue.head = 0;
	event_task_system_queue.tail = 0;
	event_task_system_queue.count = 0;

	for (i = 0; i < QUEUE_LENGTH; i++)
		event_task_system_queue.queue[i] = EV_SYS_IDLE;
}

bool put_event_task_system(task_system_ev_t event)
{
	if (QUEUE_LENGTH <= event_task_system_queue.count)
		return false;	/* cola llena: se descarta el evento */

	event_task_system_queue.count++;
	event_task_system_queue.queue[event_task_system_queue.head++] = event;

	if (QUEUE_LENGTH == event_task_system_queue.head)
		event_task_system_queue.head = 0;

	return true;
}

task_system_ev_t get_event_task_system(void)
{
	task_system_ev_t event;

	if (0 == event_task_system_queue.count)
		return EV_SYS_IDLE;

	event_task_system_queue.count--;
	event = event_task_system_queue.queue[event_task_system_queue.tail];
	event_task_system_queue.queue[event_task_system_queue.tail++] = EV_SYS_IDLE;

	if (QUEUE_LENGTH == event_task_system_queue.tail)
		event_task_system_queue.tail = 0;

	return event;
}

bool any_event_task_system(void)
{
	return (0 < event_task_system_queue.count);
}

/********************** end of file ******************************************/
