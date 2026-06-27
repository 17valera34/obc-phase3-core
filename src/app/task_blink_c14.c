#include "task_blink_c14.h"

#include <stdint.h>

#include "drivers/led.h"
#include "stm32f1xx.h"

/**
 * @brief Test configuration flag.
 * @note Set to 1U to simulate task hang condition for FDIR testing.
 */
#define TEST_HANGING 0U

/**
 * @brief Toggles LED C14.
 * @note Contains watchdog/FDIR test logic if TEST_HANGING is enabled.
 */
void task_blink_c14(void)
{
#if (TEST_HANGING != 0U)
    static uint32_t counter = 0U;
    counter++;
    
    /* Simulate deadlock after 10 executions */
    if (counter > 10U)
    {
        while (1)
        {
            __NOP();
        }
    }
#endif

    led_c14_toggle();
}
