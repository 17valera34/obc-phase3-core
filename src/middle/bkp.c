#include "bkp.h"

#include "stm32f1xx.h"

/**
 * @brief Initializes the Backup Domain interface.
 * @note Enables peripheral clocks and unlocks write access to Backup Registers (BKP).
 */
void bkp_init(void)
{
    /* Enable peripheral clocks for Backup Interface and Power Interface */
    RCC->APB1ENR |= RCC_APB1ENR_BKPEN | RCC_APB1ENR_PWREN;
    
    /* Disable Backup Domain write protection (DBP bit) to allow modifications */
    PWR->CR |= PWR_CR_DBP;
}