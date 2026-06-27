#include "uart.h"

#include <stddef.h>

#include "stm32f1xx.h"

/**
 * @brief Initializes USART1 and peripheral DMA1 Channel 4.
 * @param cpu_freq Current peripheral clock frequency (HZ).
 * @param baudrate Target communication speed (bps).
 * @note Configures PA9 as Alternate Function Push-Pull and PA10 as Floating Input.
 */
void uart1_init(uint32_t cpu_freq, uint32_t baudrate)
{
    /* Enable clocks for GPIOA, USART1, and DMA1 */
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;
    RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
    RCC->AHBENR |= RCC_AHBENR_DMA1EN;

    /* Reset pin configuration for PA9 (TX) and PA10 (RX) */
    GPIOA->CRH &= ~(uint32_t)(GPIO_CRH_MODE9 | GPIO_CRH_MODE10);
    GPIOA->CRH &= ~(uint32_t)(GPIO_CRH_CNF9 | GPIO_CRH_CNF10);

    /* Configure PA9: Output mode, max speed 50MHz, Alternate Function Push-Pull */
    GPIOA->CRH |= (uint32_t)(GPIO_CRH_MODE9_0 | GPIO_CRH_MODE9_1);
    GPIOA->CRH |= (uint32_t)GPIO_CRH_CNF9_1;

    /* Configure PA10: Input mode, Floating Input */
    GPIOA->CRH |= (uint32_t)GPIO_CRH_CNF10_0;

    /* Set baudrate with rounding to nearest integer */
    USART1->BRR = (cpu_freq + baudrate / 2U) / baudrate;
    USART1->CR1 |= (uint32_t)(USART_CR1_UE | USART_CR1_TE);

    /* Disable DMA1 Channel 4 before configuration */
    DMA1_Channel4->CCR &= ~(uint32_t)DMA_CCR_EN;
    while ((DMA1_Channel4->CCR & DMA_CCR_EN) != 0U)
    {
        __NOP();
    }

    /* Configure DMA: Memory-to-Peripheral, Memory Increment, High Priority */
    DMA1_Channel4->CCR  = (uint32_t)(DMA_CCR_DIR | DMA_CCR_MINC | DMA_CCR_PL_1);
    DMA1_Channel4->CPAR = (uint32_t)&(USART1->DR);
    DMA1_Channel4->CMAR = 0U;
    
    /* Enable USART1 DMA transmitter request */
    USART1->CR3 |= (uint32_t)USART_CR3_DMAT;
}

/**
 * @brief Checks if USART1 hardware or DMA transmission is active.
 * @return 1U if busy, 0U if idle.
 */
uint8_t uart1_tx_is_busy(void)
{
    /* Check if DMA channel is enabled and has data remaining */
    if (((DMA1_Channel4->CCR & DMA_CCR_EN) != 0U) && (DMA1_Channel4->CNDTR > 0U))
    {
        return 1U;
    }

    /* Check if physical hardware Transmission Complete flag is cleared */
    if ((USART1->SR & USART_SR_TC) == 0U)
    {
        return 1U;
    }

    return 0U;
}

/**
 * @brief Initiates non-blocking UART transmission using DMA.
 * @param buf Pointer to data buffer.
 * @param len Data block length in bytes.
 * @return 1U if transmission successfully initiated, 0U if parameters invalid.
 */
uint8_t uart1_send_dma(const char* buf, uint16_t len)
{
    if ((buf == NULL) || (len == 0U))
    {
        return 0U;
    }

    /* Wait until current transfer completes */
    while (uart1_tx_is_busy() != 0U)
    {
        __NOP();
    }

    /* Disable DMA channel to write configuration registers */
    DMA1_Channel4->CCR &= ~(uint32_t)DMA_CCR_EN;
    DMA1->IFCR = (uint32_t)(DMA_IFCR_CGIF4 | DMA_IFCR_CTCIF4 | DMA_IFCR_CHTIF4 | DMA_IFCR_CTEIF4);

    /* Clear TC flag per manual sequence (read SR then clear bit) */
    volatile uint32_t tmp = USART1->SR;
    (void)tmp;
    USART1->SR &= ~(uint32_t)USART_SR_TC;

    /* Load memory address and transfer length */
    DMA1_Channel4->CMAR  = (uint32_t)buf;
    DMA1_Channel4->CNDTR = len;
    DMA1_Channel4->CCR |= (uint32_t)DMA_CCR_EN;

    return 1U;
}