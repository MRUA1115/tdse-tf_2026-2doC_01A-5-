#include "task_sensor_interface.h"
#include "task_sensor_attribute.h"

extern task_sensor_dta_t task_sensor_dta;

bool put_event_task_sensor_scan(task_sensor_id_t sensor)
{
    if ((uint32_t)sensor >= (uint32_t)ID_SNS_QTY)
    {
        return false;
    }

    task_sensor_dta.force_one[sensor] = true;
    return true;
}

void put_event_task_sensor_scan_all(void)
{
    uint32_t i;

    for (i = 0UL; i < (uint32_t)ID_SNS_QTY; i++)
    {
        task_sensor_dta.force_one[i] = true;
    }
}

bool put_event_task_sensor_set_continuous(task_sensor_id_t sensor, bool enabled)
{
    if ((uint32_t)sensor >= (uint32_t)ID_SNS_QTY)
    {
        return false;
    }

    task_sensor_dta.continuous[sensor] = enabled;

    if (enabled)
    {
        task_sensor_dta.force_one[sensor] = true;
    }

    return true;
}

uint32_t get_task_sensor_events(void)
{
    uint32_t events = task_sensor_dta.pending_events;
    task_sensor_dta.pending_events = 0UL;

    return events;
}

uint32_t get_task_sensor_events_mask(uint32_t mask)
{
    uint32_t events = task_sensor_dta.pending_events & mask;
    task_sensor_dta.pending_events &= ~mask;

    return events;
}

bool get_task_sensor_data(task_sensor_data_t *destination)
{
    uint32_t i;

    if (destination == 0)
    {
        return false;
    }

    /* Uso previsto desde tareas cooperativas del ejecutor, no desde ISR. */
    for (i = 0UL; i < (uint32_t)ID_SNS_QTY; i++)
    {
        destination->raw[i] = task_sensor_dta.data.raw[i];
        destination->raw_valid[i] = task_sensor_dta.data.raw_valid[i];
        destination->sample_count[i] = task_sensor_dta.data.sample_count[i];
        destination->last_update_tick[i] = task_sensor_dta.data.last_update_tick[i];
    }

    return true;
}
