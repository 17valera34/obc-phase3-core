#include "rcc.h"

#include <stdint.h>

#include "stm32f1xx.h"

/**
 * @brief Initializes the system clock to 72MHz using the external oscillator (HSE).
 * @note Enables Flash prefetch, configures 2 wait states, and arms the Clock Security System (CSS).
 */
void rcc_init_72mhz(void)
{
    /* Enable Flash Prefetch Buffer and set 2 Wait States (Required for 72MHz) */
    FLASH->ACR |= FLASH_ACR_PRFTBE;
    FLASH->ACR &= ~(uint32_t)FLASH_ACR_LATENCY;
    FLASH->ACR |= (uint32_t)FLASH_ACR_LATENCY_2;

    /* Enable High-Speed External oscillator (HSE) */
    RCC->CR |= RCC_CR_HSEON;
    while ((RCC->CR & RCC_CR_HSERDY) == 0U)
    {
        __NOP();
    }

    /* Configure Bus Prescalers: AHB = 72MHz, APB2 = 72MHz, APB1 = 36MHz (Max 36MHz) */
    RCC->CFGR |= RCC_CFGR_HPRE_DIV1;
    RCC->CFGR |= RCC_CFGR_PPRE2_DIV1;
    RCC->CFGR |= RCC_CFGR_PPRE1_DIV2;

    /* Configure PLL: Source = HSE (8MHz), Multiplier = 9 -> 72MHz */
    RCC->CFGR &= ~(uint32_t)(RCC_CFGR_PLLSRC | RCC_CFGR_PLLXTPRE | RCC_CFGR_PLLMULL);
    RCC->CFGR |= (uint32_t)(RCC_CFGR_PLLSRC | RCC_CFGR_PLLMULL9);

    /* Enable PLL */
    RCC->CR |= RCC_CR_PLLON;
    while ((RCC->CR & RCC_CR_PLLRDY) == 0U)
    {
        __NOP();
    }

    /* Switch System Clock Source to PLL */
    RCC->CFGR &= ~(uint32_t)RCC_CFGR_SW;
    RCC->CFGR |= RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL)
    {
        __NOP();
    }

    /* Enable Clock Security System (CSS) for hardware fault tolerance */
    RCC->CR |= RCC_CR_CSSON;
}