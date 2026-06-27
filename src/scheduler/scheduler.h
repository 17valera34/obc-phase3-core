#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stdint.h>

#define MAX_TASKS 16U

/**
 * @brief Scheduler Task Control Block (TCB) structure.
 */
typedef struct
{
    void (*p_task)(void);     /**< Function pointer to the task callback */
    uint32_t delay;           /**< Time remaining until next execution tick (ms) */
    uint32_t period;          /**< Task execution recurrence period (ms) */
    uint32_t run;             /**< Number of pending execution requests triggered by timer */
    uint32_t is_blocked;      /**< Flag to isolate/suspend a faulty task (managed by FDIR) */
    uint32_t wcet_max_cycles; /**< Peak Worst-Case Execution Time recorded in clock cycles */
} task_t;

/**
 * @brief Initializes the cooperative scheduler structures and handles FDIR recovery.
 * @param cpu_hz System clock frequency (Hz).
 */
void os_scheduler_init(uint32_t cpu_hz);

/**
 * @brief Appends a new execution node into the scheduler queue.
 * @param task_ptr Function pointer to execute.
 * @param delay Postponement period before initial execution (ms).
 * @param period Recurrence rate (ms). Use 0U for single-shot operations.
 */
void os_task_add(void (*task_ptr)(void), uint32_t delay, uint32_t period);

/**
 * @brief Dynamically overrides the recurrence execution window of an active task node.
 * @param task_ptr Target function pointer.
 * @param new_period Updated timeline interval (ms).
 */
void os_task_new_period(void (*task_ptr)(void), uint32_t new_period);

/**
 * @brief Evaluates the current configuration to establish the minimum scheduler period.
 */
void os_scheduler_start(void);

/**
 * @brief Drives internal task delays and execution flags.
 * @note Designed to be serviced inside the periodic SysTick ISR context.
 */
void os_time_ticks(void);

/**
 * @brief Background dispatcher responsible for round-robin cooperative task processing.
 * @return 0U if an outstanding task was serviced, 1U if the loop remains completely idle.
 */
uint8_t os_dispatcher(void);

/**
 * @brief Extracts the maximum recorded WCET cycles for a specific task.
 * @param task_ptr Function pointer to the target task.
 * @return Accumulated maximum DWT clock cycles.
 */
uint32_t os_get_task_wcet_max_cycles(void (*task_ptr)(void));

/**
 * @brief Summates the peak Worst-Case Execution Time across all registered tasks.
 * @return Cumulative peak cycle count.
 */
uint32_t os_get_total_system_load(void);

/**
 * @brief Computes the CPU load over the last 1-second sampling interval.
 * @return CPU utilization scaled to parts per 1000 (e.g., 1000 = 100.0% load).
 */
uint8_t os_cpu_load_calculate(void);

#endif /* SCHEDULER_H */