#include <stdint.h>

#include "stm32f1xx.h"

/**
 * @brief Initializes GPIOC Pins 13, 14, and 15 as Push-Pull Outputs.
 * @note Max speed 2MHz to minimize EMI and power consumption.
 */
void led_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;

    /* Clear configuration bits for PC13, PC14, PC15 */
    GPIOC->CRH &= ~(uint32_t)(GPIO_CRH_MODE13 | GPIO_CRH_MODE14 | GPIO_CRH_MODE15);
    GPIOC->CRH &= ~(uint32_t)(GPIO_CRH_CNF13 | GPIO_CRH_CNF14 | GPIO_CRH_CNF15);

    /* Set MODE to 02b (Output mode, max speed 2MHz), CNF remains 00b (Push-Pull) */
    GPIOC->CRH |= (uint32_t)(GPIO_CRH_MODE13_1 | GPIO_CRH_MODE14_1 | GPIO_CRH_MODE15_1);
}

void led_c13_on(void) { GPIOC->ODR &= ~(uint32_t)(GPIO_ODR_ODR13); }

void led_c13_off(void) { GPIOC->ODR |= (uint32_t)(GPIO_ODR_ODR13); }

void led_c13_toggle(void) { GPIOC->ODR ^= (uint32_t)(GPIO_ODR_ODR13); }

void led_c14_on(void) { GPIOC->ODR &= ~(uint32_t)(GPIO_ODR_ODR14); }

void led_c14_off(void) { GPIOC->ODR |= (uint32_t)(GPIO_ODR_ODR14); }

void led_c14_toggle(void) { GPIOC->ODR ^= (uint32_t)(GPIO_ODR_ODR14); }

void led_c15_on(void) { GPIOC->ODR &= ~(uint32_t)(GPIO_ODR_ODR15); }

void led_c15_off(void) { GPIOC->ODR |= (uint32_t)(GPIO_ODR_ODR15); }

void led_c15_toggle(void) { GPIOC->ODR ^= (uint32_t)(GPIO_ODR_ODR15); }