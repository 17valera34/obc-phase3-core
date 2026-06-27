#include "drivers/adc.h"

#include "stm32f1xx.h"

void adc_init(void)
{
    /* 1. Включаем тактирование АЦП1 и порта GPIOA */
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN | RCC_APB2ENR_IOPAEN;

    /* Настраиваем делитель частоты АЦП (72 МГц / 6 = 12 МГц) */
    RCC->CFGR &= ~RCC_CFGR_ADCPRE;
    RCC->CFGR |= RCC_CFGR_ADCPRE_DIV6;

    /* 2. Настраиваем ВСЕ 6 пинов (PA0...PA5) как аналоговые входы */
    GPIOA->CRL &= ~0x00FFFFFFUL;

    /* 3. Включаем внутренний датчик температуры (CH16) и источник VREFINT (CH17) */
    ADC1->CR2 |= ADC_CR2_TSVREFE;

    /* 4. Включаем АЦП (подача питания) */
    ADC1->CR2 |= ADC_CR2_ADON;

    /* 5. Задержка на стабилизацию внутренних опорных источников */
    volatile uint32_t delay_cnt = 1000U;
    while (delay_cnt > 0U)
    {
        delay_cnt--;
    }

    /* Шаг 6: Инициализация (сброс) калибровочных регистров по мануалу */
    ADC1->CR2 |= ADC_CR2_RSTCAL;
    while ((ADC1->CR2 & ADC_CR2_RSTCAL) != 0U)
    {
        __NOP(); /* Ждем, пока аппаратная логика АЦП сбросит бит RSTCAL в 0 */
    }

    /* Теперь запускаем саму калибровку АЦП */
    ADC1->CR2 |= ADC_CR2_CAL;
    while ((ADC1->CR2 & ADC_CR2_CAL) != 0U)
    {
        __NOP(); /* Ждем, пока АЦП закончит калибровку и сбросит бит CAL в 0 */
    }

    /* 7. Настраиваем максимальное время выборки (239.5 циклов) для ВСЕХ используемых каналов */
    // Регистр SMPR2 отвечает за каналы 0..9 (включаем маски для CH0...CH5)
    ADC1->SMPR2 |= (ADC_SMPR2_SMP0 | ADC_SMPR2_SMP1 | ADC_SMPR2_SMP2 | ADC_SMPR2_SMP3 |
                    ADC_SMPR2_SMP4 | ADC_SMPR2_SMP5);

    // Регистр SMPR1 отвечает за каналы 10..17 (включаем маски для CH16 и CH17)
    ADC1->SMPR1 |= (ADC_SMPR1_SMP16 | ADC_SMPR1_SMP17);

    /* Выключаем SCAN и CONT, так как опрашиваем каналы поочередно вручную */
    ADC1->CR1 &= ~ADC_CR1_SCAN;
    ADC1->CR2 &= ~ADC_CR2_CONT;

    /* Длина регулярной последовательности L = 1 преобразование */
    ADC1->SQR1 &= ~ADC_SQR1_L;
}

uint16_t adc_read_channel(uint8_t channel)
{
    /* 1. Полностью очищаем первый слот в SQR3 (биты 4:0) перед записью нового канала */
    ADC1->SQR3 &= ~(uint32_t)0x1FU;

    /* 2. Записываем номер целевого канала (0...5, 16 или 17) */
    ADC1->SQR3 |= ((uint32_t)channel & 0x1FU);

    /* 3. Сбрасываем старый флаг окончания преобразования (EOC) */
    ADC1->SR &= ~ADC_SR_EOC;

    /* 4. Запускаем преобразование (взводим ADON для одиночного режима STM32F1) */
    ADC1->CR2 |= ADC_CR2_ADON;

    /* 5. Ждем окончания оцифровки текущего канала */
    while ((ADC1->SR & ADC_SR_EOC) == 0U)
    {
        __NOP();
    }

    /* 6. Возвращаем результат (чтение DR автоматически сбросит флаг EOC) */
    return (uint16_t)ADC1->DR;
}