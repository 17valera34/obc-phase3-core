#include "adc_scan_dma.h"

#include "drivers/adc.h"
#include "stm32f1xx.h"

static uint16_t adc_raw_buffer[8U];

/**
 * @brief Initializes ADC1 in Scan Mode integrated with DMA1 Channel 1.
 * @note Configures 8 regular channels (6 external GPIOs, 2 internal sensors).
 */
void adc_scan_dma_init(void)
{
    /* 1. Clock Enable and Bus Geometry Setup */
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN | RCC_APB2ENR_IOPAEN;
    RCC->AHBENR |= RCC_AHBENR_DMA1EN;

    /* ADC clock prescaler: 72 MHz / 6 = 12 MHz (Max 14 MHz) */
    RCC->CFGR &= ~RCC_CFGR_ADCPRE;
    RCC->CFGR |= RCC_CFGR_ADCPRE_DIV6;

    /* Configure PA0...PA5 as Analog Inputs */
    GPIOA->CRL &= ~0x00FFFFFFUL;

    /* 2. ADC Scan Mode Configuration */
    ADC1->CR1 |= ADC_CR1_SCAN;
    ADC1->CR2 &= ~ADC_CR2_CONT;      /* Single scan mode, triggered on demand */
    ADC1->CR2 |= ADC_CR2_TSVREFE;    /* Enable Temperature Sensor & VREFINT */
    ADC1->CR2 |= ADC_CR2_DMA;        /* Enable ADC DMA requests */

    /* Sequence length: 8 channels (L[3:0] = Number - 1 -> 7) */
    ADC1->SQR1 &= ~ADC_SQR1_L;
    ADC1->SQR1 |= (7U << 20U);

    /* 3. Regular Sequence Order (SQR) Mapping */
    ADC1->SQR3 = (0U << 0U)  | /* 1st conversion: Channel 0 (PA0) */
                 (1U << 5U)  | /* 2nd conversion: Channel 1 (PA1) */
                 (2U << 10U) | /* 3rd conversion: Channel 2 (PA2) */
                 (3U << 15U) | /* 4th conversion: Channel 3 (PA3) */
                 (4U << 20U) | /* 5th conversion: Channel 4 (PA4) */
                 (5U << 25U);  /* 6th conversion: Channel 5 (PA5) */

    ADC1->SQR2 = (16U << 0U) | /* 7th conversion: Channel 16 (Temp Sensor) */
                 (17U << 5U);  /* 8th conversion: Channel 17 (VREFINT) */

    /* 4. Sample Time Selection */
    /* Set maximum sample time (239.5 cycles) for impedance matching and stability */
    ADC1->SMPR2 |= (ADC_SMPR2_SMP0 | ADC_SMPR2_SMP1 | ADC_SMPR2_SMP2 | ADC_SMPR2_SMP3 |
                    ADC_SMPR2_SMP4 | ADC_SMPR2_SMP5);
    ADC1->SMPR1 |= (ADC_SMPR1_SMP16 | ADC_SMPR1_SMP17);

    /* 5. Power-Up and Calibration Sequence */
    ADC1->CR2 |= ADC_CR2_ADON;

    /* Stabilization delay for analog circuitry */
    volatile uint32_t delay_cnt = 1000U;
    while (delay_cnt > 0U)
    {
        delay_cnt--;
    }

    /* Reset calibration registers */
    ADC1->CR2 |= ADC_CR2_RSTCAL;
    while ((ADC1->CR2 & ADC_CR2_RSTCAL) != 0U)
    {
        __NOP();
    }

    /* Start calibration execution */
    ADC1->CR2 |= ADC_CR2_CAL;
    while ((ADC1->CR2 & ADC_CR2_CAL) != 0U)
    {
        __NOP();
    }

    /* 6. DMA1 Channel 1 Configuration */
    DMA1_Channel1->CPAR = (uint32_t)&(ADC1->DR);
    DMA1_Channel1->CMAR = (uint32_t)adc_raw_buffer;

    /* Config: MSIZE=16-bit, PSIZE=16-bit, Memory Increment enabled, Peripheral static */
    DMA1_Channel1->CCR = DMA_CCR_MSIZE_0 | DMA_CCR_PSIZE_0 | DMA_CCR_MINC;
}

/**
 * @brief Arm DMA and trigger asynchronous multi-channel ADC scan.
 */
void adc_start_scan(void)
{
    DMA1_Channel1->CCR &= ~DMA_CCR_EN;
    DMA1->IFCR = DMA_IFCR_CTCIF1 | DMA_IFCR_CHTIF1 | DMA_IFCR_CGIF1;
    DMA1_Channel1->CNDTR = 8U;
    DMA1_Channel1->CCR |= DMA_CCR_EN;

    /* Trigger conversions */
    ADC1->CR2 |= ADC_CR2_ADON;
}

/**
 * @brief Checks if the background DMA transfer is complete.
 * @return 1U if data packet is ready, 0U if scanning is active.
 */
uint8_t adc_is_scan_ready(void)
{
    if ((DMA1->ISR & DMA_ISR_TCIF1) != 0U)
    {
        return 1U;
    }
    return 0U;
}

/**
 * @brief Retrieves buffered ADC value by sequence index.
 * @param index Sequence index (0 to 7).
 * @return 12-bit raw ADC conversion value.
 */
uint16_t adc_get_buffered_value(uint8_t index)
{
    uint16_t val = 0U;
    if (index < 8U)
    {
        val = adc_raw_buffer[index];
    }
    return val;
}