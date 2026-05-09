#include "main.h"
#include "ADC.h"
#include "UART.h"

#define ADC_ARRAY_SIZE 20
void SystemClock_Config(void);

uint16_t get_min_arr(uint16_t *arr, int size);
uint16_t get_max_arr(uint16_t *arr, int size);
uint16_t get_avg_arr(uint16_t *arr, int size);
void mv_to_v_string(char* str, uint16_t mv);

int main(void)
{
    HAL_Init();
    SystemClock_Config();

    MX_USART2_UART_Init();
    ADC_Init();
    ADC_Start();

    uint16_t adc_values[ADC_ARRAY_SIZE];
    int idx = 0;
    char buffer[6];

    while(1)
    {
        if(adc_flag)
        {
            adc_values[idx++] = adc_value;
            if(idx == ADC_ARRAY_SIZE)
            {
                idx = 0;
                uint16_t min = ADC_to_mv(get_min_arr(adc_values, ADC_ARRAY_SIZE));
                uint16_t max = ADC_to_mv(get_max_arr(adc_values, ADC_ARRAY_SIZE));
                uint16_t avg = ADC_to_mv(get_avg_arr(adc_values, ADC_ARRAY_SIZE));

                UART_ESC("[H");
                UART_print("Min: "); mv_to_v_string(buffer,min); UART_print(buffer);
                UART_print(" Max: "); mv_to_v_string(buffer,max); UART_print(buffer);
                UART_print(" Avg: "); mv_to_v_string(buffer,avg); UART_print(buffer); UART_print("\r\n");
            }
            adc_flag = 0;
            ADC_Start();
        }
    }
}

/* Helper functions */
uint16_t get_min_arr(uint16_t *arr, int size)
{
    uint16_t min = arr[0];
    for(int i=1;i<size;i++) if(arr[i]<min) min=arr[i];
    return min;
}
uint16_t get_max_arr(uint16_t *arr, int size)
{
    uint16_t max = arr[0];
    for(int i=1;i<size;i++) if(arr[i]>max) max=arr[i];
    return max;
}
uint16_t get_avg_arr(uint16_t *arr, int size)
{
    uint32_t sum=0;
    for(int i=0;i<size;i++) sum+=arr[i];
    return sum/size;
}

void mv_to_v_string(char* str, uint16_t mv)
{
    str[0] = (mv/1000)+'0';
    str[1] = '.';
    str[2] = ((mv%1000)/100)+'0';
    str[3] = ((mv%100)/10)+'0';
    str[4] = 'V';
    str[5] = '\0';
}



/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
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
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */