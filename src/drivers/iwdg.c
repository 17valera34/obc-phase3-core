#include "iwdg.h"

#include "stm32f1xx.h"

#define IWDG_KEY_ACCESS    0x5555U
#define IWDG_KEY_RELOAD    0xAAAAU
#define IWDG_KEY_ENABLE    0xCCCCU

#define IWDG_PRESCALER_16  0x02U
#define IWDG_RELOAD_300MS  750U

/**
 * @brief Initializes Independent Watchdog (IWDG) with a ~300ms timeout.
 * @note Driven by dedicated low-speed internal RC clock (LSI ~40kHz).
 */
void iwdg_init(void)
{
    IWDG->KR  = IWDG_KEY_ACCESS;
    IWDG->PR  = IWDG_PRESCALER_16;
    IWDG->RLR = IWDG_RELOAD_300MS;
    IWDG->KR  = IWDG_KEY_RELOAD;
    IWDG->KR  = IWDG_KEY_ENABLE;
}

/**
 * @brief Refreshes IWDG counter to prevent system reset.
 */
void iwdg_kick(void) 
{ 
    IWDG->KR = IWDG_KEY_RELOAD; 
}