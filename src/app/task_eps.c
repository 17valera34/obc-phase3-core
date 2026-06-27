#include "app/task_eps.h"

#include <stddef.h>
#include <stdint.h>

#include "drivers/adc.h"
#include "drivers/adc_scan_dma.h"
#include "stm32f1xx.h"

#define VREFINT_VOLTAGE 1.201
#define VOLTAGE_DIVIDER_RATIO 1.0

static double battery_voltage = 0.0;
static uint16_t raw_bat       = 0U;
static uint16_t raw_vref      = 0U;

/**
 * @brief Electrical Power System (EPS) task.
 * @note Processes multi-channel ADC data populated via DMA background scanning.
 */
void task_eps(void)
{
    uint16_t adc_buf[8U] = {0U};

    /* Check if previous background DMA scan completed */
    if (adc_is_scan_ready() != 0U)
    {
        /* Fetch stable buffered data */
        adc_buf[0] = adc_get_buffered_value(0U); /* Battery voltage (PA0) */
        adc_buf[1] = adc_get_buffered_value(1U); /* Solar panels current (PA1) */
        adc_buf[2] = adc_get_buffered_value(2U);
        adc_buf[3] = adc_get_buffered_value(3U);
        adc_buf[4] = adc_get_buffered_value(4U);
        adc_buf[5] = adc_get_buffered_value(5U);
        adc_buf[6] = adc_get_buffered_value(6U); /* Internal temperature sensor */
        adc_buf[7] = adc_get_buffered_value(7U); /* Internal VREFINT (1.2V) */

        raw_bat  = adc_buf[0];
        raw_vref = adc_buf[7];

        /* Calculate compensated voltage using VREFINT */
        if (raw_vref > 0U)
        {
            battery_voltage = (double)raw_bat * VREFINT_VOLTAGE / (double)raw_vref;
        }

        /* Trigger next asynchronous background scan */
        adc_start_scan();
    }
}

/**
 * @brief Gets calculated battery voltage.
 * @return Voltage value in Volts.
 */
double eps_get_voltage(void) { return battery_voltage; }

// void task_eps(void)
// {
//     uint16_t adc_buf[8];

//     // Опрашиваем поочередно 6 внешних каналов (PA0...PA5)
//     adc_buf[0] = adc_read_channel(0U);  // Напряжение батареи (PA0)
//     adc_buf[1] = adc_read_channel(1U);  // Ток солнечных панелей (PA1)
//     adc_buf[2] = adc_read_channel(2U);  // PA2
//     adc_buf[3] = adc_read_channel(3U);  // PA3
//     adc_buf[4] = adc_read_channel(4U);  // PA4
//     adc_buf[5] = adc_read_channel(5U);  // PA5

//     // Опрашиваем 2 внутренних датчика
//     adc_buf[6] = adc_read_channel(16U);  // Датчик температуры MCU
//     adc_buf[7] = adc_read_channel(17U);  // Внутренний ИОН 1.2В

//     // Фиксируем данные для отладки
//     raw_bat  = adc_buf[0];
//     raw_vref = adc_buf[7];

//     if (raw_vref > 0U)
//     {
//         // double vdda = VREFINT_VOLTAGE * 4095U / (double)raw_vref;

//         // battery_voltage = raw_bat * vdda / 4095U;

//         battery_voltage = (double)raw_bat * VREFINT_VOLTAGE / (double)raw_vref;
//     }
// }

// double eps_get_voltage(void) { return battery_voltage; }