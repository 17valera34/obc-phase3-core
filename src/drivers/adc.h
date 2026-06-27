#ifndef ADC_H
#define ADC_H

#include <stdint.h>

/* Initialize ADC1 peripheral for single-conversion mode */
void adc_init(void);

/* Read raw value from the default configured channel */
uint16_t adc_read(void);

/* Read raw value from a specific ADC channel dynamically */
uint16_t adc_read_channel(uint8_t channel);

#endif /* ADC_H */