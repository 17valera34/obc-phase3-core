#include "scheduler.h"

#include <stddef.h>

#include "drivers/led.h"
#include "middle/bkp.h"
#include "middle/fdir.h"
#include "stm32f1xx.h"

static task_t task_list[MAX_TASKS];

static uint32_t os_task_runtime_ms = 0U;
static size_t os_current_task_idx  = 0U;
static uint8_t os_task_is_running  = 0U;

static uint32_t current_cpu_freq = 0U;
static uint32_t os_min_period_ms = 0xFFFFFFFFU;
static uint32_t os_busy_cycles   = 0U;

/**
 * @brief Computes the CPU load over the last 1-second sampling interval.
 * @return CPU utilization scaled to parts per 1000 (e.g., 1000 = 100.0% load).
 * @note Flushes the accumulated active CPU cycle counter upon execution.
 */
uint8_t os_cpu_load_calculate(void)
{
    uint32_t load = 0U;

    if (current_cpu_freq >= 100U)
    {
        uint32_t divisor = current_cpu_freq / 1000U;  /* 72,000,000 / 1000 = 72,000 cycles per 0.1% */
        load             = os_busy_cycles / divisor;

        if (load > 1000U)
        {
            load = 1000U;
        }
    }

    /* Reset the active cycle accumulator for the next telemetry period */
    os_busy_cycles = 0U;

    return (uint8_t)load;
}

/**
 * @brief Extracts the maximum recorded WCET cycles for a specific task.
 * @param task_ptr Function pointer to the target task.
 * @return Accumulated maximum DWT clock cycles.
 */
uint32_t os_get_task_wcet_max_cycles(void (*task_ptr)(void))
{
    for (size_t i = 0U; i < MAX_TASKS; i++)
    {
        if (task_list[i].p_task == task_ptr)
        {
            return task_list[i].wcet_max_cycles;
        }
    }
    return 0U;
}

/**
 * @brief Summates the peak Worst-Case Execution Time across all registered tasks.
 * @return Cumulative peak cycle count.
 */
uint32_t os_get_total_system_load(void)
{
    uint32_t total_wcet = 0U;

    for (size_t i = 0U; i < MAX_TASKS; i++)
    {
        if (task_list[i].p_task != NULL)
        {
            total_wcet += task_list[i].wcet_max_cycles;
        }
    }

    return total_wcet;
}

/**
 * @brief Initializes the cooperative scheduler structures and handles FDIR recovery.
 * @param cpu_hz System clock frequency (Hz).
 * @note Inspects the backup domain registers (BKP) to re-engage task block lists
 * across persistent watchdogs or software reset loops.
 */
void os_scheduler_init(uint32_t cpu_hz)
{
    current_cpu_freq = cpu_hz;

    for (size_t i = 0U; i < MAX_TASKS; i++)
    {
        task_list[i].p_task          = NULL;
        task_list[i].delay           = 0U;
        task_list[i].period          = 0U;
        task_list[i].run             = 0U;
        task_list[i].is_blocked      = 0U;
        task_list[i].wcet_max_cycles = 0U;
    }

    /* Restore FDIR context if the backup registers contain valid signatures */
    if (BKP->DR10 != BKP_MAGIC_NUMBER)
    {
        BKP->DR1  = 0U;
        BKP->DR2  = 0U;
        BKP->DR10 = BKP_MAGIC_NUMBER;
    }
    else
    {
        uint32_t blocked_mask = BKP->DR1;
        if (blocked_mask != 0U)
        {
            for (size_t i = 0U; i < MAX_TASKS; i++)
            {
                uint32_t bit_pos = (uint32_t)i + 1U;
                if ((blocked_mask & (1U << bit_pos)) != 0U)
                {
                    task_list[i].is_blocked = 1U;
                }
            }
        }
    }
}

/**
 * @brief Evaluates the current configuration to establish the minimum scheduler period.
 */
void os_scheduler_start(void)
{
    uint32_t min_period_ms = 0xFFFFFFFFU;

    /* Scan the active, non-blocked task sequence to isolate the shortest periodicity */
    for (size_t i = 0U; i < MAX_TASKS; i++)
    {
        if ((task_list[i].p_task != NULL) && (task_list[i].is_blocked == 0U) &&
            (task_list[i].period > 0U))
        {
            if (task_list[i].period < min_period_ms)
            {
                min_period_ms = task_list[i].period;
            }
        }
    }

    if (min_period_ms != 0xFFFFFFFFU)
    {
        os_min_period_ms = min_period_ms;
    }
}

/**
 * @brief Appends a new execution node into the scheduler queue.
 * @param task_ptr Function pointer to execute.
 * @param delay Postponement period before initial execution (ms).
 * @param period Recurrence rate (ms). Use 0U for single-shot operations.
 */
void os_task_add(void (*task_ptr)(void), uint32_t delay, uint32_t period)
{
    for (size_t i = 0U; i < MAX_TASKS; i++)
    {
        if (task_list[i].p_task == NULL)
        {
            __disable_irq();
            task_list[i].p_task = task_ptr;
            task_list[i].delay  = delay;
            task_list[i].period = period;
            task_list[i].run    = 0U;
            __enable_irq();
            break;
        }
    }
}

/**
 * @brief Dynamically overrides the recurrence execution window of an active task node.
 * @param task_ptr Target function pointer.
 * @param new_period Updated timeline interval (ms).
 */
void os_task_new_period(void (*task_ptr)(void), uint32_t new_period)
{
    for (size_t i = 0U; i < MAX_TASKS; i++)
    {
        if (task_list[i].p_task == task_ptr)
        {
            __disable_irq();
            task_list[i].period = new_period;
            if (task_list[i].delay > new_period)
            {
                task_list[i].delay = new_period;
            }

            os_scheduler_start();

            __enable_irq();
            break;
        }
    }
}

/**
 * @brief Drives internal task delays and execution flags.
 * @note Designed to be serviced inside the periodic SysTick ISR context.
 */
void os_time_ticks(void)
{
    for (size_t i = 0U; i < MAX_TASKS; i++)
    {
        if (task_list[i].p_task != NULL)
        {
            if (task_list[i].delay > 0U)
            {
                task_list[i].delay--;
            }

            if (task_list[i].delay == 0U)
            {
                if (task_list[i].run < 255U)
                {
                    task_list[i].run++;
                }

                if (task_list[i].period > 0U)
                {
                    task_list[i].delay = task_list[i].period;
                }
                else
                {
                    task_list[i].delay = 0xFFFFFFFFU;
                }
            }
        }
    }
}

/**
 * @brief Background dispatcher responsible for round-robin cooperative task processing.
 * @return 0U if an outstanding task was serviced, 1U if the loop remains completely idle.
 */
uint8_t os_dispatcher(void)
{
    static size_t next_search_idx = 0U;

    for (size_t count = 0; count < MAX_TASKS; count++)
    {
        size_t i               = (next_search_idx + count) % MAX_TASKS;
        void (*callback)(void) = NULL;

        __disable_irq();
        if ((task_list[i].p_task != NULL) && (task_list[i].run > 0U) && (task_list[i].is_blocked == 0U))
        {
            task_list[i].run--;
            callback = task_list[i].p_task;

            if (task_list[i].period == 0U)
            {
                task_list[i].p_task = NULL;
            }
        }
        __enable_irq();

        if (callback != NULL)
        {
            next_search_idx = (i + 1U) % MAX_TASKS;

            __disable_irq();
            os_task_runtime_ms  = 0U;
            os_current_task_idx = i;
            os_task_is_running  = 1U;
            __enable_irq();

            /* Measure actual hardware cycle execution limits using DWT peripheral */
            uint32_t start_cycles = DWT->CYCCNT;
            callback();
            uint32_t end_cycles = DWT->CYCCNT;

            uint32_t delta = end_cycles - start_cycles;
            if (delta > task_list[i].wcet_max_cycles)
            {
                task_list[i].wcet_max_cycles = delta;
            }

            os_busy_cycles += delta;

            __disable_irq();
            os_task_runtime_ms  = 0U;
            os_current_task_idx = 0U;
            os_task_is_running  = 0U;
            __enable_irq();

            return 0U;
        }
    }

    return 1U;
}

/**
 * @brief System Tick Interrupt Service Routine.
 * @note Tracks task durations and forces recovery resets on WCET/deadline overflows.
 */
void SysTick_Handler(void)
{
    os_time_ticks();

    /* Monitor execution deadlines to trap frozen tasks or logic hangs */
    if (os_task_is_running != 0U)
    {
        os_task_runtime_ms++;
        if (os_task_runtime_ms > os_min_period_ms)
        {
            /* Isolate the rogue task index and record fault into Backup Domain */
            uint32_t bit_pos = (uint32_t)os_current_task_idx + 1U;
            BKP->DR1 |= (1U << bit_pos);
            
            /* Trigger an immediate system hot reset */
            NVIC_SystemReset();
        }
    }
}