#ifndef ADC_SCAN_DMA_H
#define ADC_SCAN_DMA_H

#include <stdint.h>

/**
 * @brief Initializes ADC1 in Scan Mode integrated with DMA1 Channel 1.
 */
void adc_scan_dma_init(void);

/**
 * @brief Arm DMA and trigger asynchronous multi-channel ADC scan.
 */
void adc_start_scan(void);

/**
 * @brief Checks if the background DMA transfer is complete.
 * @return 1U if data packet is ready, 0U if scanning is active.
 */
uint8_t adc_is_scan_ready(void);

/**
 * @brief Retrieves buffered ADC value by sequence index.
 * @param index Sequence index (0 to 7).
 * @return 12-bit raw ADC conversion value.
 */
uint16_t adc_get_buffered_value(uint8_t index);

#endif /* ADC_SCAN_DMA_H */