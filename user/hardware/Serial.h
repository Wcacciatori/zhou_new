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
#include <stdint.h>
#include <stddef.h>

/* WiFi 默认配置（可在编译前重定义） */
#ifndef WIFI_CFG_SSID
#define WIFI_CFG_SSID      "333"
#endif
#ifndef WIFI_CFG_PWD
#define WIFI_CFG_PWD       "021029Yy"
#endif
#ifndef WIFI_CFG_HOST
#define WIFI_CFG_HOST      "192.168.3.225"   // 上位机 IP（PC 作为 TCP 服务器）
#endif
#ifndef WIFI_CFG_PORT
#define WIFI_CFG_PORT      9000              // 上位机监听端口
#endif

#define WIFI_RX_BUF_SIZE         256
#define WIFI_AT_DEFAULT_TIMEOUT  5000U
#define WIFI_CHUNK_PAYLOAD       512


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
void WifiSerial_ReconfigBaudrate(uint32_t baudrate);
uint8_t WifiSerial_AutoDetectBaudrate(void);
void WifiSerial_SendByte(uint8_t Byte);
void WifiSerial_SendArray(uint8_t *Array, uint16_t Length);
void WifiSerial_SendString(char *String);
void WifiSerial_Printf(char *format, ...);
uint16_t WifiSerial_Available(void);
uint8_t  WifiSerial_ReadByte(uint8_t *data);
uint16_t WifiSerial_ReadLine(uint8_t *buf, uint16_t max_len);
uint8_t  Wifi_AT_SendCmd(const char *cmd, const char *ack, uint32_t timeout_ms);
uint8_t  Wifi_TCP_Send(const uint8_t *buf, uint16_t len, uint32_t timeout_ms);
uint8_t  Wifi_Connect_AP_TCP(const char *ssid, const char *pwd, const char *host, uint16_t port);

/* WiFi 串口自检：通过 USART6 发 AT，再经串口1 回显 */
void Wifi_Serial_SelfTest(void);

#endif
