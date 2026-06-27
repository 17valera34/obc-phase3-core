#ifndef UART_H
#define UART_H

#include <stdint.h>

/**
 * @brief Initializes USART1 and peripheral DMA1 Channel 4.
 * @param cpu_freq Current peripheral clock frequency (Hz).
 * @param baudrate Target communication speed (bps).
 */
void uart1_init(uint32_t cpu_freq, uint32_t baudrate);

/**
 * @brief Initiates non-blocking UART transmission using DMA.
 * @param buf Pointer to data buffer.
 * @param len Data block length in bytes.
 * @return 1U if transmission successfully initiated, 0U if parameters invalid.
 */
uint8_t uart1_send_dma(const char* buf, uint16_t len);

/**
 * @brief Checks if USART1 hardware or DMA transmission is active.
 * @return 1U if busy, 0U if idle.
 */
uint8_t uart1_tx_is_busy(void);

#endif /* UART_H */