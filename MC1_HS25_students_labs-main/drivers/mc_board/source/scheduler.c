/* ----------------------------------------------------------------------------
 * --  _____       ______  _____                                              -
 * -- |_   _|     |  ____|/ ____|                                             -
 * --   | |  _ __ | |__  | (___    Institute of Embedded Systems              -
 * --   | | | '_ \|  __|  \___ \   Zurich University of                       -
 * --  _| |_| | | | |____ ____) |  Applied Sciences                           -
 * -- |_____|_| |_|______|_____/   8401 Winterthur, Switzerland               -
 * ------------------------------------------------------------------------- */
/**
 *  \brief  Implementation of module scheduler.
 *
 *  This implementation uses the Timer 2 instead of the SYSTICK. This minimizes
 *  interferences as the SYSTICK is used by the ST HAL.
 * ------------------------------------------------------------------------- */

/* Standard includes */
#include <stdbool.h>

/* User includes */
#include "scheduler.h"
#include "hal_timer.h"

/* -- Macros --------------------------------------------------------------- */
#define NULL                ((void *)0)
#define SYSTICK_1MS         (47900u - 1u)   /* 96 MHz / 96000 -> 1ms */


/* -- Variables with module-wide scope ------------------------------------- */
static scheduler_task_t *first_task_in_list = NULL;
static uint32_t tick_count = 0u;    /* the current time in ticks; incremented
                                       by TIM2 IRQ*/

/* -- Local function declarations ------------------------------------------ */
static void scheduler_check_tasks(void);
static void scheduler_task_add(scheduler_task_t *task);
static void scheduler_task_remove(scheduler_task_t *task);
static bool schedule_is_elapsed(scheduler_task_t *task);
void TIM2_IRQHandler(void);

/* -- Public function definitions ------------------------------------------ */

/*
 *  See header file
 */
void scheduler_init(void)
{
    /* init timer2 with a clock source frequency of 84MHz
           --> generate a timer2 interrupt every 1ms */
    hal_timer_base_init_t timer_init;
    TIM2_ENABLE();
    TIM2_RESET();

    timer_init.mode = HAL_TIMER_MODE_UP;
    timer_init.run_mode = HAL_TIMER_RUN_CONTINOUS;
    timer_init.prescaler = 0u;
    timer_init.count = SYSTICK_1MS; // Counter every 1ms

    hal_timer_init_base(TIM2, timer_init);
    hal_timer_irq_set(TIM2, HAL_TIMER_IRQ_UE, ENABLE);
    hal_timer_start(TIM2);
}

/*
 *  See header file
 */
void scheduler_register_task(scheduler_task_t *task,
                             scheduler_callback_t callback,
                             uint32_t period_ms)
{
    if(!task)
    {
        return;
    }

    /* initialize task object */
    task->callback = callback;
    task->period_ms = period_ms;
    task->elapsed_at = (tick_count + period_ms);

    scheduler_task_add(task);
}

/*
 *  See header file
 */
void scheduler_unregister_task(scheduler_task_t *task)
{
    scheduler_task_remove(task);
}


#ifdef TESTING
uint32_t scheduler_task_list_len(void)
{
    uint32_t task_count = 0U;
    scheduler_task_t *task = (scheduler_task_t*)0U;
    scheduler_task_t **it = &task;

    *it = first_task_in_list;
    while(*it)
    {
        task_count++;
        *it = (*it)->next;
    }

    return task_count;
}


int32_t scheduler_task_list_contains(scheduler_task_t *task)
{
    int32_t position_in_list = -1;
    scheduler_task_t *current = (scheduler_task_t*)0U;
    scheduler_task_t **it = &current;
    bool found = false;

    *it = first_task_in_list;
    while(*it)
    {
        position_in_list++;
        if(*it == task)
        {
            found = true;
            break;
        }
        *it = (*it)->next;
    }

    if(!found)
    {
        position_in_list = -1;
    }

    return position_in_list;
}


uint32_t scheduler_get_tick_count(void)
{
    return tick_count;
}


void scheduler_set_tick_count(uint32_t new_tick_count)
{
    tick_count = new_tick_count;
}
#endif


/* -- Interrupt function definitions --------------------------------------- */
/**
 *  \brief  Interrupt handler for timer2
 *          Increment the millisecond based tick_count and check whether a task
 *          is due for execution.
 */
void TIM2_IRQHandler(void)
{
    hal_timer_irq_clear(TIM2, HAL_TIMER_IRQ_UE);

    tick_count++;

    /* go through the list of task objects */
    scheduler_check_tasks();
}

/* -- Local function definitions ------------------------------------------- */

/**
 *  \brief  Go through task list and check if to execute, do so if needed.
 */
static void scheduler_check_tasks(void)
{
    scheduler_task_t *item = first_task_in_list;

    while(item != NULL) {
        if(schedule_is_elapsed(item)) {
            if(item->callback != NULL) {
                item->callback();
            }

            /* reschedule task for the next execution */
            item->elapsed_at += item->period_ms;
        }

        /* go to next task object in the list */
        item = item->next;
    }
}

/**
 *  \brief  Adds a new task object to the beginning of the list.
 *  \param  task : Pointer to task object to be added to list.
 */
static void scheduler_task_add(scheduler_task_t *task)
{
    if (task != NULL) {
        /* start of critical section: list update must not be interrupted */
        hal_timer_stop(TIM2);

        if (first_task_in_list != NULL) {
            /* the previously first task in the list now becomes the second
               task in the list */
            task->next = first_task_in_list;
        }
        else {
            /* set null pointer indicating that the added task is the last
               in the list */
            task->next = NULL;
        }

        /* make the start of the list point to the inserted task object */
        first_task_in_list = task;

        /* end of critical section: Timer interrupts reenabled */
        hal_timer_start(TIM2);
    }
}


/**
 *  \brief  Removes a given task from the scheduler task list.
 *  \param  task : Pointer to task object to be removed from the list.
 */
static void scheduler_task_remove(scheduler_task_t *task)
{
    scheduler_task_t *i_task = first_task_in_list;

    if(!task)
    {
        return;
    }

    /* start of critical section: list update must not be interrupted */
    hal_timer_stop(TIM2);
    task->callback = NULL;

    if(task == first_task_in_list) {
        /* Alter the pointer to the start of the list if we are removing the
           first object of the list*/
        first_task_in_list = task->next;
    }  else {
        /* Otherwise iterate through the list and remove the specified task
           object */
        while (i_task != NULL) {
            if (i_task->next == task){
                i_task->next = task->next;
                break;
            }
            i_task = i_task->next;
        }
    }

    /* end of critical section: Timer interrupts reenabled */
    hal_timer_start(TIM2);
}


/**
 *  \brief  Checks if the task needs to be executed (is elapsed).
 *  \param  task : Task object to check
 */
static bool schedule_is_elapsed(scheduler_task_t *task)
{
    bool ret_val = false;

    /*
     * Special overflow case, assuming uint32_t ...
     *
     * ( tick_count + task->period_ms ) <= tick_count
     *
     * First overflow has to be handled like the
     * default case. Following overflows have to
     * return false regarding is_elapsed.
     * */
    if((tick_count + task->period_ms) <= tick_count)
    {
        if((tick_count + task->period_ms) > task->elapsed_at)
        {
            return ret_val;
        }
    }

    if(tick_count >= task->elapsed_at)
    {
        ret_val = true;
    }

    return ret_val;
}

