#include "fdir.h"
#include "drivers/led.h"
#include "stm32f1xx.h"

static reset_system_t os_system_reset_cause = RESET_UNKNOWN;

/**
 * @brief Evaluates and latches the MCU hardware reset source from the RCC CSR register.
 * @note Clears the hardware reset flags immediately after evaluation to ensure 
 * subsequent resets are captured accurately.
 */
void reset_system_cause(void)
{
    /* Capture reset status register state before clearing flags */
    uint32_t rcc_csr = RCC->CSR;

    /* Evaluate flags in order of precedence (specific overrides generic) */
    if ((rcc_csr & RCC_CSR_SFTRSTF) != 0U)
    {
        os_system_reset_cause = RESET_FDIR;
        led_c13_on();
    }
    else if ((rcc_csr & RCC_CSR_IWDGRSTF) != 0U)
    {
        os_system_reset_cause = RESET_IWDG;
    }
    else if ((rcc_csr & RCC_CSR_PORRSTF) != 0U)
    {
        os_system_reset_cause = RESET_POWER_ON;
    }
    else
    {
        os_system_reset_cause = RESET_UNKNOWN;
    }

    /* Clear reset flags to guarantee a clean slate for the next boot cycle */
    RCC->CSR |= RCC_CSR_RMVF;
}

/**
 * @brief Retrieves the latched system reset cause.
 * @return reset_system_t Latched cause code.
 */
reset_system_t os_get_reset_cause(void) 
{ 
    return os_system_reset_cause; 
}