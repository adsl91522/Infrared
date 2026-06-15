#include "uart.h"

#define RX_BUFFER 256

static uint8_t rxch1, rxch2;
static uint8_t rxstr1[RX_BUFFER], rxstr2[RX_BUFFER];
static uint16_t rx_index1, rx_index2;

UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;

static void MX_USART1_UART_Init(void);
static void MX_USART2_UART_Init(void);

PUTCHAR_PROTOTYPE
{
	HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, 0xFFFF);
	return ch;
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	/* Console */
	if(huart->Instance == USART1)
	{
		rxstr1[rx_index1++] = rxch1;

		if (rxch1 == '\n' || rxch1 == '\r') {
			printf("%s", rxstr1);
			/* LED */
			if (memcmp((char *)rxstr1, "LED 0", strlen("LED 0")) == 0) {
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_SET);
				printf("OK\r\n");
			} else if (memcmp((char *)rxstr1, "LED 1", strlen("LED 1")) == 0) {
				HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_RESET);
				printf("OK\r\n");
			/* sensor status */
			} else if (memcmp((char *)rxstr1, "read status", strlen("read status")) == 0) {
				  printf("t1: %d 'C, t1 err: %d\r\n",
						  	  	  	  	  	  	  	  sensor_state.temp_1,
													  sensor_state.t1_err_code);
				  printf("t2: %d 'C, t2 err: %d\r\n", sensor_state.temp_2,
						  	  	  	  	  	  	  	  sensor_state.t2_err_code);
				  printf("ex volt: %d.%d V, ex volt err: %d\r\n",
						  	  	  	  	  	  	  	  sensor_state.exter_volt / 10,
						  	  	  	  	  	  	  	  sensor_state.exter_volt % 10,
													  sensor_state.ex_volt_err_code);
				  printf("batt %d.%d V\r\n", sensor_state.batt_volt / 10, sensor_state.batt_volt % 10);
			/* config to nvs */
			} else if (memcmp((char *)rxstr1, "erase config", strlen("erase config")) == 0) {
				erase_storage();
				printf("erase storage OK\r\n");
			} else if (memcmp((char *)rxstr1, "write config serial", strlen("write config serial")) == 0) {
				if (strlen((char *)rxstr1 + strlen("write config serial") + 2) == 8) {
					uint64_t serail = (uint32_t)strtoll((char *)rxstr1 + strlen("write config serial") + 1, NULL, 16);
					write_storage(SERIAL, serail);
				} else {
					printf("write config serial error\r\n");
				}
			} else if (memcmp((char *)rxstr1, "write config mac", strlen("write config mac")) == 0) {
				if (strlen((char *)rxstr1 + strlen("write config mac") + 2) == 16) {
					char s_mac_h[9] = {0};
					char s_mac_l[9] = {0};
					uint32_t u_mac_h = 0;
					uint32_t u_mac_l = 0;
					uint64_t mac = 0;
					strncpy(s_mac_h, (char *)rxstr1 + strlen("write config mac") + 1, 8);
					strncpy(s_mac_l, (char *)rxstr1 + strlen("write config mac") + 9, 8);
					u_mac_h = (uint32_t)strtoll(s_mac_h, NULL, 16);
					u_mac_l = (uint32_t)strtoll(s_mac_l, NULL, 16);
					mac = u_mac_h;
					mac <<= 32;
					mac += u_mac_l;
					write_storage(MAC, mac);
				} else {
					printf("write config mac error\r\n");
				}
			}  else if (memcmp((char *)rxstr1, "write config abpkey", strlen("write config abpkey")) == 0) {
				if (strlen((char *)rxstr1 + strlen("write config abpkey") + 2) == 32) {
					char s_key_1[9] = {0};
					char s_key_2[9] = {0};
					char s_key_3[9] = {0};
					char s_key_4[9] = {0};
					uint32_t u_key_1 = 0;
					uint32_t u_key_2 = 0;
					uint32_t u_key_3 = 0;
					uint32_t u_key_4 = 0;
					uint64_t key_h = 0;
					uint64_t key_l = 0;
					strncpy(s_key_1, (char *)rxstr1 + strlen("write config abpkey") + 1, 8);
					strncpy(s_key_2, (char *)rxstr1 + strlen("write config abpkey") + 9, 8);
					strncpy(s_key_3, (char *)rxstr1 + strlen("write config abpkey") + 17, 8);
					strncpy(s_key_4, (char *)rxstr1 + strlen("write config abpkey") + 25, 8);
					u_key_1 = (uint32_t)strtoll(s_key_1, NULL, 16);
					u_key_2 = (uint32_t)strtoll(s_key_2, NULL, 16);
					key_h = u_key_1;
					key_h <<= 32;
					key_h += u_key_2;
					write_storage(ABP_KEY_H, key_h);
					u_key_3 = (uint32_t)strtoll(s_key_3, NULL, 16);
					u_key_4 = (uint32_t)strtoll(s_key_4, NULL, 16);
					key_l = u_key_3;
					key_l <<= 32;
					key_l += u_key_4;
					write_storage(ABP_KEY_L, key_l);
				} else {
					printf("write config abpkey error\r\n");
				}
			} else if (memcmp((char *)rxstr1, "read config serial", strlen("read config serial")) == 0) {
				uint64_t ret = read_storage(SERIAL);
				uint32_t u_mac_h = ret & 0xFFFFFFFF;
//				uint32_t u_mac_l = (ret >> 32) & 0xFFFFFFFF;
				if (ret == -1) {
					printf("read config serial error\r\n");
				} else {
					printf("read config serial = %08x\r\n", (unsigned int) u_mac_h);
				}
			} else if (memcmp((char *)rxstr1, "read config mac", strlen("read config mac")) == 0) {
				uint64_t ret = read_storage(MAC);
				uint32_t u_mac_h = (ret >> 32) & 0xFFFFFFFF;
				uint32_t u_mac_l = ret & 0xFFFFFFFF;
				if (ret == -1) {
					printf("read config mac error\r\n");
				} else {
					printf("read config mac = %08x%08x\r\n", (unsigned int) u_mac_h, (unsigned int) u_mac_l);
				}
			} else if (memcmp((char *)rxstr1, "read config abpkey", strlen("read config abpkey")) == 0) {
				uint64_t ret_h = read_storage(ABP_KEY_H);
				uint32_t u_key_hh = (ret_h >> 32) & 0xFFFFFFFF;
				uint32_t u_key_hl = ret_h & 0xFFFFFFFF;

				uint64_t ret_l = read_storage(ABP_KEY_L);
				uint32_t u_key_lh = (ret_l >> 32) & 0xFFFFFFFF;
				uint32_t u_key_ll = ret_l & 0xFFFFFFFF;

				if (ret_h == -1 || ret_l == -1) {
					printf("read config abpkey error\r\n");
				} else {
					printf("read config abpkey = %08x%08x%08x%08x\r\n",
										(unsigned int) u_key_hh,
										(unsigned int) u_key_hl,
										(unsigned int) u_key_lh,
										(unsigned int) u_key_ll);
				}
			}
			memset(rxstr1, '\0', sizeof(rxstr1));
			rx_index1 = 0;
		}
		HAL_UART_Receive_IT(&huart1, &rxch1, 1);
	}
	/* LoRa */
	if(huart->Instance == USART2)
	{
		rxstr2[rx_index2++] = rxch2;

		if (rxch2 == '\n' || rxch2 == '\r') {
			printf("%s", rxstr2);
			memset(rxstr2, '\0', sizeof(rxstr2));
			rx_index2 = 0;
		}
		HAL_UART_Receive_IT(&huart2, &rxch2, 1);
	}
}

int lora_send_cmd(char *cmd, uint32_t timeout, const char* response_match, int retry_cnt,
				int delay_retry_time, int delay_retry_cnt)
{
	int n_retry_cnt = retry_cnt;
	uint32_t n_time = HAL_GetTick();
	printf("%s\r\n", cmd);
	while (retry_cnt-- > 0) {
		HAL_UART_Transmit(&huart2, (uint8_t *)cmd, strlen(cmd), 0xFFFF);

		while (HAL_GetTick() - n_time < timeout) {
			if (memcmp((char *)rxstr2, response_match, strlen(response_match)) == 0) {
//				memset(rxstr2, '\0', sizeof(rxstr2));
//				rx_index2 = 0;
				return 0;
			}
		}
		n_time = HAL_GetTick();
		printf("lora send cmd timeout, retry count = %d\r\n", retry_cnt);
	}
	if (delay_retry_cnt-- > 0) {
		printf("lora send command not responded, retry after delay, cnt = %d\r\n", delay_retry_cnt);
		HAL_Delay(delay_retry_time);
		lora_send_cmd(cmd, timeout, response_match, n_retry_cnt, delay_retry_time, delay_retry_cnt);
	}
	return -1;
}

void lora_uplink_status(char *serial, char *mac, uint8_t t1, uint8_t t1_err, uint8_t t2, uint8_t t2_err,
								uint8_t ex_volt, uint8_t ex_volt_err, uint8_t batt_volt)
{
	char str[128];
	memset(str, '\0', sizeof(str));
	snprintf(str, sizeof(str), "AT+SEND=120:0:%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%02x%02x%02x%02x%02x%02x%02x\r\n",
			serial[0], serial[1], serial[2], serial[3],	serial[4], serial[5], serial[6], serial[7],
			mac[0], mac[1], mac[2], mac[3], mac[4], mac[5],	mac[6], mac[7],
			mac[8], mac[9], mac[10], mac[11], mac[12], mac[13],	mac[14], mac[15],
			t1, t1_err, t2, t2_err, ex_volt, ex_volt_err, batt_volt);
	lora_send_cmd(str, 10 * 1000, NULL, 1, 1000, 1);
}

void lora_init(void)
{
	char str_temp[128];

	printf("lora init\r\n");

	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET);	// NRST
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_SET);		// BOOT
	HAL_Delay(1000);
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_RESET);
	HAL_Delay(1000);

	lora_send_cmd("AT\r\n", 1 * 1000, "OK", 3, 10 * 1000, 10);
	/* AT+FATRS. All LoRaWAN and radio configuration parameters
	 * will be set to default value and trig a MCU reset */
	lora_send_cmd("AT+FATRS\r\n", 10 * 1000, NULL, 3, 10 * 1000, 10);
	HAL_Delay(100);
	lora_send_cmd("AT+VER=?\r\n", 1 * 1000, "OK", 3, 10 * 1000, 10);
	lora_send_cmd("AT+BAND=0\r\n", 1 * 1000, "OK", 3, 10 * 1000, 10);
	memset(str_temp, '\0', sizeof(str_temp));
	snprintf(str_temp, sizeof(str_temp), "AT+DADDR=%c%c:%c%c:%c%c:%c%c\r\n",
			storage_val.mac[8], storage_val.mac[9], storage_val.mac[10], storage_val.mac[11],
			storage_val.mac[12], storage_val.mac[13], storage_val.mac[14], storage_val.mac[15]);
	lora_send_cmd(str_temp, 1 * 1000, "OK", 3, 10 * 1000, 10);
#if OTAA
	lora_send_cmd("AT+DEUI=11:11:11:11:11:11:11:55\r\n", 1 * 1000, "OK", 3, 10 * 1000, 10);
	lora_send_cmd("AT+APPEUI=99:99:99:99:99:99:99:99\r\n", 1 * 1000, "OK", 3, 10 * 1000, 10);
	lora_send_cmd("AT+APPKEY=A1:51:45:E4:AF:03:B6:BD:50:4C:DC:58:55:17:3D:1B\r\n", 1 * 1000, "OK", 3, 10 * 1000, 10);
#elif ABP
	memset(str_temp, '\0', sizeof(str_temp));
	snprintf(str_temp, sizeof(str_temp), "AT+APPSKEY=%c%c:%c%c:%c%c:%c%c:%c%c:%c%c:%c%c:%c%c:%c%c:%c%c:%c%c:%c%c:%c%c:%c%c:%c%c:%c%c\r\n",
			storage_val.abp_key[0], storage_val.abp_key[1], storage_val.abp_key[2], storage_val.abp_key[3],
			storage_val.abp_key[4],	storage_val.abp_key[5],	storage_val.abp_key[6],	storage_val.abp_key[7],
			storage_val.abp_key[8], storage_val.abp_key[9], storage_val.abp_key[10], storage_val.abp_key[11],
			storage_val.abp_key[12], storage_val.abp_key[13], storage_val.abp_key[14], storage_val.abp_key[15],
			storage_val.abp_key[16], storage_val.abp_key[17], storage_val.abp_key[18], storage_val.abp_key[19],
			storage_val.abp_key[20], storage_val.abp_key[21], storage_val.abp_key[22], storage_val.abp_key[23],
			storage_val.abp_key[24], storage_val.abp_key[25], storage_val.abp_key[26], storage_val.abp_key[27],
			storage_val.abp_key[28], storage_val.abp_key[29], storage_val.abp_key[30], storage_val.abp_key[31]);
	lora_send_cmd(str_temp, 1 * 1000, "OK", 3, 10 * 1000, 10);
	memset(str_temp, '\0', sizeof(str_temp));
	snprintf(str_temp, sizeof(str_temp), "AT+NWKSKEY=%c%c:%c%c:%c%c:%c%c:%c%c:%c%c:%c%c:%c%c:%c%c:%c%c:%c%c:%c%c:%c%c:%c%c:%c%c:%c%c\r\n",
			storage_val.abp_key[0], storage_val.abp_key[1], storage_val.abp_key[2], storage_val.abp_key[3],
			storage_val.abp_key[4],	storage_val.abp_key[5],	storage_val.abp_key[6],	storage_val.abp_key[7],
			storage_val.abp_key[8], storage_val.abp_key[9], storage_val.abp_key[10], storage_val.abp_key[11],
			storage_val.abp_key[12], storage_val.abp_key[13], storage_val.abp_key[14], storage_val.abp_key[15],
			storage_val.abp_key[16], storage_val.abp_key[17], storage_val.abp_key[18], storage_val.abp_key[19],
			storage_val.abp_key[20], storage_val.abp_key[21], storage_val.abp_key[22], storage_val.abp_key[23],
			storage_val.abp_key[24], storage_val.abp_key[25], storage_val.abp_key[26], storage_val.abp_key[27],
			storage_val.abp_key[28], storage_val.abp_key[29], storage_val.abp_key[30], storage_val.abp_key[31]);
	lora_send_cmd(str_temp, 1 * 1000, "OK", 3, 10 * 1000, 10);
#endif
	lora_send_cmd("AT+TXP=0\r\n", 1 * 1000, "OK", 3, 10 * 1000, 10);
	lora_send_cmd("AT+ADR=0\r\n", 1 * 1000, "OK", 3, 10 * 1000, 10);
	lora_send_cmd("AT+DR=5\r\n", 1 * 1000, "OK", 3, 10 * 1000, 10);
//	lora_send_cmd("AT+RX1FQ=923300000:600000:8\r\n", 1 * 1000, "OK", 3, 10 * 1000, 10);
//	lora_send_cmd("AT+RX2FQ=923300000\r\n", 1 * 1000, "OK", 3, 10 * 1000, 10);
	lora_send_cmd("AT+SAVE\r\n", 1 * 1000, "OK", 3, 10 * 1000, 10);
	lora_send_cmd("AT+JOIN=0\r\n", 10 * 1000, "+EVT:JOINED", 10, 60 * 10 * 1000, 10);
}

void uart_init(void)
{
	  MX_USART1_UART_Init();
	  MX_USART2_UART_Init();
}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  huart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart1.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart1, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart1, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */
  HAL_UART_Receive_IT(&huart1, &rxch1, 1);
  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 9600;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */
  HAL_UART_Receive_IT(&huart2, &rxch2, 1);
  /* USER CODE END USART2_Init 2 */

}
