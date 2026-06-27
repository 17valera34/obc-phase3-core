#include "wcet.h"

#include <stdint.h>

#include "stm32f1xx.h"

/**
 * @brief Initializes the Worst-Case Execution Time (WCET) measurement profiling hardware.
 * @note Enables the Debug Exception and Monitor Control Register (DEMCR) trace 
 * block and arms the Data Watchpoint and Trace (DWT) cycle counter.
 */
void wcet_init(void)
{
    /* Enable Core Debug trace and monitoring block to unlock DWT peripheral */
    CoreDebug->DEMCR |= (uint32_t)CoreDebug_DEMCR_TRCENA_Msk;
    
    /* Clear execution cycle counter register */
    DWT->CYCCNT = 0U;
    
    /* Enable DWT cycle counter configuration bit */
    DWT->CTRL |= (uint32_t)DWT_CTRL_CYCCNTENA_Msk;
}