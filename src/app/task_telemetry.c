#include "task_telemetry.h"

#include <stdint.h>
#include <stdio.h>

#include "drivers/uart.h"
#include "middle/bkp.h"
#include "middle/fdir.h"
#include "scheduler/scheduler.h"
#include "stm32f1xx.h"
#include "task_blink_c14.h"
#include "task_eps.h"

static char tx_buf[128U];

/**
 * @brief Telemetry task.
 * @note Collects system metrics and broadcasts them asynchronously via UART DMA.
 */
void task_telemetry(void)
{
    /* Drop execution if previous DMA transmission is active */
    if (uart1_tx_is_busy() != 0U)
    {
        return;
    }

    reset_system_t reset_cause = os_get_reset_cause();
    uint32_t bkp_err           = BKP->DR1;
    double data                = eps_get_voltage();
    uint32_t wcet_eps          = os_get_task_wcet_max_cycles(task_eps);
    uint8_t cpu_load           = os_cpu_load_calculate();

    int32_t len = snprintf(tx_buf, (size_t)sizeof(tx_buf),
                           "RESET:%u | BKP_ERR:%lu | CPU_LOAD: %u | DATA:%.3f | WCET_EPS:%lu\r\n",
                           reset_cause, bkp_err, cpu_load, data, wcet_eps);

    if (len < 0)
    {
        return;
    }

    uart1_send_dma(tx_buf, (uint16_t)len);
}