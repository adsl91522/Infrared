/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2022 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;
DMA_HandleTypeDef hdma_adc1;

TIM_HandleTypeDef htim3;

/* USER CODE BEGIN PV */

static uint32_t adc_buf[4] = { 0 };
static uint32_t htim_cnt = 0;
static bool button = false;
static bool temp_err_flag = false;
static bool volt_err_flag = false;

sensor_state_t sensor_state;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_ADC1_Init(void);
static void MX_TIM3_Init(void);
/* USER CODE BEGIN PFP */

static int read_solar_panel_temp_1(void);
static int read_solar_panel_temp_2(void);
static int read_extern_volt(void);
static int read_batt(void);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

void HAL_GPIO_EXTI_Rising_Callback(uint16_t GPIO_Pin)
{
	if (GPIO_Pin == GPIO_PIN_8) {
		printf("Button click\r\n");
		button = true;
	}
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	/* timer every 1 s */
    if (htim == (&htim3)) {
    	/* adc read handler */
        sensor_state.temp_1 = read_solar_panel_temp_1();
        sensor_state.temp_2 = read_solar_panel_temp_2();
        sensor_state.exter_volt = ((read_extern_volt() / 100) - 8);
        sensor_state.batt_volt = (read_batt() / 100);

        if (sensor_state.temp_1 < 0 || sensor_state.temp_1 > 50) {
        	sensor_state.t1_err_code = true;
        } else {
        	sensor_state.t1_err_code = false;
        }

        if (sensor_state.temp_2 < 0 || sensor_state.temp_2 > 50) {
        	sensor_state.t2_err_code = true;
        } else {
        	sensor_state.t2_err_code = false;
        }

        if (sensor_state.exter_volt < 250 || sensor_state.exter_volt > 420) {
        	sensor_state.ex_volt_err_code = true;
        } else {
        	sensor_state.ex_volt_err_code = false;
        }

#if (CONFIG_MASTER_BOARD == 1)
        htim_cnt++;
        /* keep alive 5 min */
        if (htim_cnt == 5 * 60) {
        	htim_cnt = 0;
        	button = true;
        }
#endif
//        printf("temp 1 %d, temp 2 %d, extern volt %d, batt %d\r\n",
//      			  	  	 temp_1,
//      					 temp_2,
//      					 exter_volt,
//						 batt_volt);
    }
}

/* read solar panel temperature (J3) */
static int read_solar_panel_temp_1(void)
{
	float T1 = 273.15;
	float T2 = 273.15 + 25.00;
	float B = 3950.0;			// B value
	float R1 = 5000.0;			// 5k
	float RNTC = 10000.0;		// 10k

	uint32_t adc = (((adc_buf[1] * 3300) / 4095) - 80);
//	printf("t1 adc value %ld\r\n", adc);
	float ntc_current_1 = (3300 - adc) / R1;
	float ntc_rt_1 = adc / ntc_current_1;
//	printf("ntc_rt_1 = %ld\r\n", (uint32_t)ntc_rt_1 * 10000);
	float ntc_temp_1 = (B * T2) / (T2 * (log(ntc_rt_1) - log(RNTC)) + B);
	ntc_temp_1 -= T1;

	return ntc_temp_1;
}

/* read solar panel temperature (J8) */
static int read_solar_panel_temp_2(void)
{
	float T1 = 273.15;
	float T2 = 273.15 + 25.00;
	float B = 3950.0;			// B value
	float R1 = 5000.0;			// 5k
	float RNTC = 10000.0;		// 10k

	uint32_t adc = (((adc_buf[2] * 3300) / 4095) - 80);
//	printf("t2 adc value %ld\r\n", adc);
	float ntc_current_2 = (3300 - adc) / R1;
	float ntc_rt_2 = adc / ntc_current_2;
//	printf("ntc_rt_2 = %ld\r\n", (uint32_t)ntc_rt_2 * 10000);
	float ntc_temp_2 = (B * T2) / (T2 * (log(ntc_rt_2) - log(RNTC)) + B);
	ntc_temp_2 -= T1;

	return ntc_temp_2;
}

static int read_extern_volt(void)
{
	return (((adc_buf[0] * 3300) / 4095) * 16.66);
}

static int read_batt(void)
{
	return (((adc_buf[3] * 3300) / 4095) * 1.33);
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_ADC1_Init();
  MX_TIM3_Init();
  /* USER CODE BEGIN 2 */

  update_storage();
  uart_init();

#if (CONFIG_MASTER_BOARD == 1)
  printf("===== Solar Panel Monitoring System (Master) =====\r\n");
#else
  printf("===== Solar Panel Monitoring System (Slave) =====\r\n");
#endif
  printf("Firmware version: %d.%d.%d\r\n",
		  CONFIG_APP_MAJOR_VERSION,
		  CONFIG_APP_MINOR_VERSION,
		  CONFIG_APP_BUILD_VERSION);
  printf("Region: AS923\r\n");
  printf("========================================\r\n");

#if (CONFIG_MASTER_BOARD == 1)
  lora_init();
  HAL_Delay(1000);
#endif
  button = true;

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */

  while (1)
  {
	  /* button event handler */
	  if (button == true) {
		  button = false;
		  printf("t1: %d 'C, t1 err: %d\r\n", sensor_state.temp_1,
				  	  	  	  	  	  	  	  sensor_state.t1_err_code);
		  printf("t2: %d 'C, t2 err: %d\r\n", sensor_state.temp_2,
				  	  	  	  	  	  	  	  sensor_state.t2_err_code);
		  printf("ex volt: %d.%d V, ex volt err: %d\r\n",
				  	  	  	  	  	  	  	  sensor_state.exter_volt / 10,
											  sensor_state.exter_volt % 10,
											  sensor_state.ex_volt_err_code);
		  printf("batt %d.%d V\r\n", sensor_state.batt_volt / 10,
				  	  	  	  	  	 sensor_state.batt_volt % 10);

		  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, 0);
		  lora_uplink_status(storage_val.serial, storage_val.mac, sensor_state.temp_1, sensor_state.t1_err_code,
				  	  	  	 sensor_state.temp_2, sensor_state.t2_err_code, sensor_state.exter_volt / 10,
							 sensor_state.ex_volt_err_code, sensor_state.batt_volt);
		  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, 1);
	  }

      /* sensor exception event handler */
      if (sensor_state.t1_err_code == true || sensor_state.t2_err_code == true) {

    	  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, 0);
    	  HAL_Delay(150);
    	  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, 1);
    	  HAL_Delay(850);
    	  if (temp_err_flag == false) {
    		  temp_err_flag = true;
    		  lora_uplink_status(storage_val.serial, storage_val.mac, sensor_state.temp_1, sensor_state.t1_err_code,
    				  	  	  	 sensor_state.temp_2, sensor_state.t2_err_code, sensor_state.exter_volt / 10,
    							 sensor_state.ex_volt_err_code, sensor_state.batt_volt);
    	  }
      } else {
    	  temp_err_flag = false;
      }

      if (sensor_state.ex_volt_err_code == true) {
//    	  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, 0);
//    	  HAL_Delay(100);
//    	  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, 1);
//    	  HAL_Delay(400);
    	  if (volt_err_flag == false) {
    		  volt_err_flag = true;
    		  lora_uplink_status(storage_val.serial, storage_val.mac, sensor_state.temp_1, sensor_state.t1_err_code,
    				  	  	  	 sensor_state.temp_2, sensor_state.t2_err_code, sensor_state.exter_volt / 10,
    							 sensor_state.ex_volt_err_code, sensor_state.batt_volt);
    	  }
      } else {
    	  volt_err_flag = false;
      }

	  HAL_Delay(100);
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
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
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSIDiv = RCC_HSI_DIV1;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV1;
  RCC_OscInitStruct.PLL.PLLN = 8;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion)
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.ScanConvMode = ADC_SCAN_ENABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SEQ_CONV;
  hadc1.Init.LowPowerAutoWait = ENABLE;
  hadc1.Init.LowPowerAutoPowerOff = ENABLE;
  hadc1.Init.ContinuousConvMode = ENABLE;
  hadc1.Init.NbrOfConversion = 4;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.DMAContinuousRequests = ENABLE;
  hadc1.Init.Overrun = ADC_OVR_DATA_OVERWRITTEN;
  hadc1.Init.SamplingTimeCommon1 = ADC_SAMPLETIME_160CYCLES_5;
  hadc1.Init.SamplingTimeCommon2 = ADC_SAMPLETIME_160CYCLES_5;
  hadc1.Init.OversamplingMode = DISABLE;
  hadc1.Init.TriggerFrequencyMode = ADC_TRIGGER_FREQ_HIGH;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_4;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLINGTIME_COMMON_1;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_5;
  sConfig.Rank = ADC_REGULAR_RANK_2;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_6;
  sConfig.Rank = ADC_REGULAR_RANK_3;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_7;
  sConfig.Rank = ADC_REGULAR_RANK_4;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */
  HAL_ADC_Start_DMA(&hadc1, adc_buf, 4);
  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief TIM3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM3_Init(void)
{

  /* USER CODE BEGIN TIM3_Init 0 */

  /* USER CODE END TIM3_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM3_Init 1 */

  /* USER CODE END TIM3_Init 1 */
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 63999;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 1000;
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
  if (HAL_TIM_Base_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim3, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM3_Init 2 */
  HAL_TIM_Base_Start_IT(&htim3);
  /* USER CODE END TIM3_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Channel1_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel1_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel1_IRQn);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_SET);

  /*Configure GPIO pin : PA8 */
  GPIO_InitStruct.Pin = GPIO_PIN_8;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : PC6 */
  GPIO_InitStruct.Pin = GPIO_PIN_6;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : PB5 */
  GPIO_InitStruct.Pin = GPIO_PIN_5;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : PB7 */
  GPIO_InitStruct.Pin = GPIO_PIN_7;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : PB8 */
  GPIO_InitStruct.Pin = GPIO_PIN_8;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI4_15_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI4_15_IRQn);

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
