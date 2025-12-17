#ifndef __SERIAL_H
#define __SERIAL_H

#include "stm32f4xx.h"                  // Device header
#include "stm32f4xx_rcc.h"
#include "stm32f4xx_gpio.h"
#include "stm32f4xx_usart.h"
#include "stdio.h"
#include "stdarg.h"
#include "misc.h"
#include "Delay.h"


void Serial_Init(void);
void Serial_SendByte(uint8_t Byte);
uint8_t Serial_GetRxData(void);//获取数据
void USART1_IRQHandler(void);
void USART6_IRQHandler(void);
void Serial_Printf(char *format, ...);
void Serial_SendArray(uint8_t *Array, uint16_t Length);//发送数组
void Serial_SendString(char *String);//发送字符串
void Serial_SendNumber(int32_t Number, uint8_t Length);//发送十进制数字
uint8_t Serial_GetRxFlag(void);//获取接受中断信号
void compute_check(uint8_t *sumcheck, uint8_t *addcheck, uint8_t data_buf[19]);

/* 新增：USART6 专用接口，用于 WiFi 模块通信 */
void WifiSerial_Init(void);
void WifiSerial_SendByte(uint8_t Byte);
void WifiSerial_SendArray(uint8_t *Array, uint16_t Length);
void WifiSerial_SendString(char *String);
void WifiSerial_Printf(char *format, ...);
uint16_t WifiSerial_Available(void);
uint8_t  WifiSerial_ReadByte(uint8_t *data);
uint16_t WifiSerial_ReadLine(uint8_t *buf, uint16_t max_len);

/* WiFi 串口自检：通过 USART6 发 AT，再经串口1 回显 */
void Wifi_Serial_SelfTest(void);

#endif
