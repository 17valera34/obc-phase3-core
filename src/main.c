#include <stdbool.h>
#include <stdint.h>

#include "app/task_blink_c14.h"
#include "app/task_blink_c15.h"
#include "app/task_eps.h"
#include "app/task_telemetry.h"
#include "drivers/adc.h"
#include "drivers/adc_scan_dma.h"
#include "drivers/iwdg.h"
#include "drivers/led.h"
#include "drivers/rcc.h"
#include "drivers/uart.h"
#include "middle/bkp.h"
#include "middle/fdir.h"
#include "middle/wcet.h"
#include "scheduler/scheduler.h"
#include "stm32f1xx.h"

/**
 * @brief Application entry point. Core system initialization and main execution loop.
 * @return int Standard termination code (unreachable).
 */
int main(void)
{
    uint32_t cpu_freq;

    /* 1. Low-Level Core Hardware Initialization */
    bkp_init();

    led_init();
    led_c13_off();
    led_c14_off();
    led_c15_off();

    /* Capture and evaluate system reset state from hardware registers */
    reset_system_cause();

    /* 2. Clock Tree & Communication Interface Configuration */
    if (BKP->DR2 == BKP_HSE_FAIL)
    {
        /* Fallback mode: Run on Internal RC oscillator (HSI) if HSE failed previously */
        cpu_freq = 8000000U;
    }
    else
    {
        /* Standard flight configuration: Run on External Oscillator at 72MHz */
        rcc_init_72mhz();
        cpu_freq = 72000000U;
        uart1_init(cpu_freq, 9600U);
    }

    /* 3. Peripherals & Profiling Infrastructure */
    adc_scan_dma_init();
    adc_start_scan();
    wcet_init();

    /* 4. Flight Software Scheduler and Task Registration */
    os_scheduler_init(cpu_freq);
    os_task_add(task_blink_c14, 0U, 1000U);
    os_task_add(task_blink_c15, 1U, 1500U);
    os_task_add(task_telemetry, 2U, 1000U);
    os_task_add(task_eps,       3U, 100U);

    /* Compute system safety margins and deadlines based on registered active tasks */
    os_scheduler_start();

    /* Configure SysTick timer interrupt for a strict 1ms heartbeat */
    SysTick_Config(cpu_freq / 1000U);

    /* Enable Independent Watchdog (IWDG) right before starting the loop */
    iwdg_init();

    /* 5. Main Asynchronous Operational Loop */
    while (true)
    {
        /* Refresh hardware watchdog counter */
        iwdg_kick();

        /* Execute ready tasks in a cooperative round-robin sequence */
        if (os_dispatcher() == 1U)
        {
            /* Enter Sleep Mode (Wait For Interrupt) to save power when pipeline is idle */
            __WFI();
        }
    }
}