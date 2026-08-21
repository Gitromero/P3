#include "main.h"
#include "ADC.h"
#include "UART.h"
#include "FrequencyMeasure.h"

#define ADC_ARRAY_SIZE       20U
#define REPORT_INTERVAL_MS   500U

void SystemClock_Config(void);

static uint16_t get_min_arr(const uint16_t *arr, uint32_t size);
static uint16_t get_max_arr(const uint16_t *arr, uint32_t size);
static uint16_t get_avg_arr(const uint16_t *arr, uint32_t size);
static void print_mv_2dp(uint16_t mv);

int main(void)
{
    HAL_Init();
    SystemClock_Config();

    /*
     * SystemClock_Config() below produces 40 MHz SYSCLK/HCLK/PCLK1/PCLK2:
     * 4 MHz MSI * 20 / 2 = 40 MHz.
     */
    SystemCoreClockUpdate();

    UART_Init();
    ADC_Init();

    /*
     * TIM2 now owns the ADC sampling schedule. Do not start ADC conversions
     * from main, otherwise the samples will no longer be uniformly spaced.
     */
    FrequencyMeasure_Init(FREQ_SAMPLE_RATE_HZ);

    uint16_t adc_values[ADC_ARRAY_SIZE];
    uint32_t adc_idx = 0;

    uint16_t min_mv = 0;
    uint16_t max_mv = 0;
    uint16_t avg_mv = 0;

    uint32_t report_sample_count = 0;
    const uint32_t samples_per_report =
        (FREQ_SAMPLE_RATE_HZ * REPORT_INTERVAL_MS) / 1000U;

    UART_print("Signal measurement ready\r\n");

    while (1)
    {
        if (ADC_flag)
        {
            /*
             * Copy the ISR-owned value immediately, then release the flag.
             */
            uint16_t sample = ADC_value;
            ADC_flag = 0U;

            FrequencyMeasure_ProcessSample(sample);

            adc_values[adc_idx++] = sample;

            if (adc_idx >= ADC_ARRAY_SIZE)
            {
                adc_idx = 0U;

                /*
                 * As required by the previous ADC assignment, only convert
                 * min/max/average after processing the 20 raw samples.
                 */
                min_mv = ADC_to_mv(get_min_arr(adc_values, ADC_ARRAY_SIZE));
                max_mv = ADC_to_mv(get_max_arr(adc_values, ADC_ARRAY_SIZE));
                avg_mv = ADC_to_mv(get_avg_arr(adc_values, ADC_ARRAY_SIZE));
            }

            report_sample_count++;

            if (report_sample_count >= samples_per_report)
            {
                report_sample_count = 0U;

                UART_print("Min: ");
                print_mv_2dp(min_mv);
                UART_print(" V  Max: ");
                print_mv_2dp(max_mv);
                UART_print(" V  Avg: ");
                print_mv_2dp(avg_mv);
                UART_print(" V  Freq: ");

                if (measured_frequency_hz == 0U) {
                    UART_print("---");
                } else {
                    UART_print_uint(measured_frequency_hz);
                }

                UART_print(" Hz\r\n");

                frequency_ready = 0U;
            }
        }
    }
}

static uint16_t get_min_arr(const uint16_t *arr, uint32_t size)
{
    uint16_t min = arr[0];

    for (uint32_t i = 1U; i < size; ++i) {
        if (arr[i] < min) {
            min = arr[i];
        }
    }

    return min;
}

static uint16_t get_max_arr(const uint16_t *arr, uint32_t size)
{
    uint16_t max = arr[0];

    for (uint32_t i = 1U; i < size; ++i) {
        if (arr[i] > max) {
            max = arr[i];
        }
    }

    return max;
}

static uint16_t get_avg_arr(const uint16_t *arr, uint32_t size)
{
    uint32_t sum = 0U;

    for (uint32_t i = 0U; i < size; ++i) {
        sum += arr[i];
    }

    return (uint16_t)(sum / size);
}

static void print_mv_2dp(uint16_t mv)
{
    /*
     * No stdio/stdlib/string conversion functions.
     * Millivolts -> x.xx volts, rounded to nearest 10 mV.
     */
    uint16_t centivolts = (uint16_t)((mv + 5U) / 10U);

    UART_write((char)('0' + ((centivolts / 100U) % 10U)));
    UART_write('.');
    UART_write((char)('0' + ((centivolts / 10U) % 10U)));
    UART_write((char)('0' + (centivolts % 10U)));
}

/**
 * @brief System Clock Configuration
 *
 * MSI range 6 = 4 MHz
 * PLL: 4 MHz / 1 * 20 / 2 = 40 MHz
 * AHB  = 40 MHz
 * APB1 = 40 MHz
 * APB2 = 40 MHz
 */
void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1)
        != HAL_OK) {
        Error_Handler();
    }

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_MSI;
    RCC_OscInitStruct.MSIState = RCC_MSI_ON;
    RCC_OscInitStruct.MSICalibrationValue = 0;
    RCC_OscInitStruct.MSIClockRange = RCC_MSIRANGE_6;

    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_MSI;
    RCC_OscInitStruct.PLL.PLLM = 1;
    RCC_OscInitStruct.PLL.PLLN = 20;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV7;
    RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
    RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;

    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
        Error_Handler();
    }

    RCC_ClkInitStruct.ClockType =
        RCC_CLOCKTYPE_HCLK |
        RCC_CLOCKTYPE_SYSCLK |
        RCC_CLOCKTYPE_PCLK1 |
        RCC_CLOCKTYPE_PCLK2;

    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2)
        != HAL_OK) {
        Error_Handler();
    }
}

void Error_Handler(void)
{
    __disable_irq();
    while (1) {
    }
}