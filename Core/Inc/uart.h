#ifndef __UART_H
#define __UART_H

#include "main.h"

int lora_send_cmd(char *cmd, uint32_t timeout, const char* response_match, int retry_cnt,
				int delay_retry_time, int delay_retry_cnt);

void lora_uplink_status(char *serial, char *mac, uint8_t t1, uint8_t t1_err, uint8_t t2, uint8_t t2_err,
								uint8_t ex_volt, uint8_t ex_volt_err, uint8_t batt_volt);
void rs485_print(char *str);

void lora_init(void);

void uart_init(void);

#endif /* __UART_H */
