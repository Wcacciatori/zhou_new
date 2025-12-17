#include "Serial.h"
#include "main.h"
#include <string.h>

uint16_t Serial_RxData;
uint8_t Serial_RxFlag;

/* =========================
 *  WiFi 串口中断接收缓冲
 * ========================= */
static volatile uint8_t  wifi_rx_buf[WIFI_RX_BUF_SIZE];
static volatile uint16_t wifi_rx_head = 0;
static volatile uint16_t wifi_rx_tail = 0;
static volatile uint8_t  wifi_rx_overflow = 0;

extern	OS_EVENT *Sem_Task_UR;
extern	OS_ERR err;

/* 默认串口仍使用 USART1，保留给调试/蓝牙等 */
#define TransUSART USART1

//void Serial_Init()//串口初始化--zhou!备用
//{
//	
//	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART6, ENABLE);
//	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);

////PA11-接受  PA12	-发送
//	GPIO_PinAFConfig(GPIOA, GPIO_PinSource11, GPIO_AF_USART6);
//	GPIO_PinAFConfig(GPIOA, GPIO_PinSource12, GPIO_AF_USART6);

//	
//	GPIO_InitTypeDef GPIO_InitStructure;
//	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
//	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
//	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;
//	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
//	GPIO_InitStructure.GPIO_Speed = GPIO_High_Speed;
//	GPIO_Init(GPIOA , &GPIO_InitStructure);
//	
//	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
//	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
//	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_12;
//	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
//	GPIO_InitStructure.GPIO_Speed = GPIO_High_Speed;
//	GPIO_Init(GPIOA , &GPIO_InitStructure);
//	
//	USART_InitTypeDef USART_InitStructure;
//	USART_InitStructure.USART_BaudRate = 9600;
//	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
//	USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
//	USART_InitStructure.USART_Parity = USART_Parity_No;
//	USART_InitStructure.USART_StopBits = USART_StopBits_1;
//	USART_InitStructure.USART_WordLength = USART_WordLength_8b;
//	USART_Init(USART6, &USART_InitStructure);
//	
//	USART_ITConfig (USART6, USART_IT_RXNE, ENABLE);
//	
//	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
//	
//	NVIC_InitTypeDef NVIC_InitStructure;
//	NVIC_InitStructure.NVIC_IRQChannel = USART6_IRQn;
//	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
//	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
//	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
//	NVIC_Init(&NVIC_InitStructure);
//	
//	USART_Cmd(USART6, ENABLE);
//}

/* 串口1 初始化：保持原有功能（调试/蓝牙） */
void Serial_Init(void)
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);

	// PA10: RX, PA9: TX
	GPIO_PinAFConfig(GPIOA, GPIO_PinSource10, GPIO_AF_USART1);
	GPIO_PinAFConfig(GPIOA, GPIO_PinSource9,  GPIO_AF_USART1);

	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_9;
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;
	GPIO_InitStructure.GPIO_Speed = GPIO_High_Speed;
	GPIO_Init(GPIOA , &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
	GPIO_Init(GPIOA , &GPIO_InitStructure);

	USART_InitTypeDef USART_InitStructure;
	USART_InitStructure.USART_BaudRate            = 115200;
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode                = USART_Mode_Tx | USART_Mode_Rx;
	USART_InitStructure.USART_Parity              = USART_Parity_No;
	USART_InitStructure.USART_StopBits            = USART_StopBits_1;
	USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
	USART_Init(USART1, &USART_InitStructure);

	USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);

	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

	NVIC_InitTypeDef NVIC_InitStructure;
	NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
	NVIC_Init(&NVIC_InitStructure);

	USART_Cmd(USART1, ENABLE);
}


/* 串口6 初始化：专门给 WiFi 模块 (PA11 RX, PA12 TX) 使用 */
void WifiSerial_Init(void)
{
	GPIO_InitTypeDef  GPIO_InitStructure;
	USART_InitTypeDef USART_InitStructure;
	NVIC_InitTypeDef  NVIC_InitStructure;

	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART6, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);

	// PA11: RX, PA12: TX
	GPIO_PinAFConfig(GPIOA, GPIO_PinSource11, GPIO_AF_USART6);
	GPIO_PinAFConfig(GPIOA, GPIO_PinSource12, GPIO_AF_USART6);

	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_11;
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;
	GPIO_InitStructure.GPIO_Speed = GPIO_High_Speed;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_12;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	/* 初始化时使用115200波特率，与ESP8266默认波特率匹配 */
	USART_InitStructure.USART_BaudRate            = 115200;
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode                = USART_Mode_Tx | USART_Mode_Rx;
	USART_InitStructure.USART_Parity              = USART_Parity_No;
	USART_InitStructure.USART_StopBits            = USART_StopBits_1;
	USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
	USART_Init(USART6, &USART_InitStructure);

	USART_ITConfig(USART6, USART_IT_RXNE, ENABLE);

	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	NVIC_InitStructure.NVIC_IRQChannel = USART6_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
	NVIC_Init(&NVIC_InitStructure);

	USART_Cmd(USART6, ENABLE);
}


/* 重新配置WiFi串口波特率 */
void WifiSerial_ReconfigBaudrate(uint32_t baudrate)
{
	USART_InitTypeDef USART_InitStructure;
	
	USART_Cmd(USART6, DISABLE);
	USART_InitStructure.USART_BaudRate            = baudrate;
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode                = USART_Mode_Tx | USART_Mode_Rx;
	USART_InitStructure.USART_Parity              = USART_Parity_No;
	USART_InitStructure.USART_StopBits            = USART_StopBits_1;
	USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
	USART_Init(USART6, &USART_InitStructure);
	USART_Cmd(USART6, ENABLE);
	
	Serial_Printf("WiFi Serial reconfigured to %d baud\r\n", baudrate);
}

/* 自动检测ESP8266波特率 */
uint8_t WifiSerial_AutoDetectBaudrate(void)
{
	uint32_t baudrates[] = {115200, 9600, 57600, 76800, 230400, 460800, 921600};
	uint8_t baudrate_count = sizeof(baudrates) / sizeof(baudrates[0]);
	
	Serial_Printf("Auto-detecting ESP8266 baudrate...\r\n");
	
	for (uint8_t i = 0; i < baudrate_count; i++)
	{
		Serial_Printf("Trying %d baud...\r\n", baudrates[i]);
		
		/* 重新配置到测试波特率 */
		WifiSerial_ReconfigBaudrate(baudrates[i]);
		delay_ms(100); // 等待波特率切换
		
		/* 清空接收缓冲区 */
		wifi_rx_head = wifi_rx_tail;
		
		/* 发送AT命令测试 */
		WifiSerial_Printf("AT\r\n");
		delay_ms(500); // 等待响应
		
		/* 检查是否收到OK响应 */
		char resp[64] = {0};
		uint16_t idx = 0;
		uint8_t ch;
		
		while (WifiSerial_ReadByte(&ch) && idx < sizeof(resp) - 1)
		{
			resp[idx++] = (char)ch;
			resp[idx] = '\0';
		}
		
		/* 检查响应中是否包含"OK" */
		if (strstr(resp, "OK") != NULL)
		{
			Serial_Printf("SUCCESS: ESP8266 detected at %d baud\r\n", baudrates[i]);
			return 1; // 成功检测到波特率
		}
	}
	
	Serial_Printf("ERROR: Failed to auto-detect ESP8266 baudrate\r\n");
	return 0; // 检测失败
}
	
void Serial_SendByte(uint8_t Byte)//发送单个字节
{
	// 默认通过串口1发送
	USART_SendData(TransUSART, Byte);
	while(USART_GetFlagStatus(TransUSART, USART_FLAG_TXE) == RESET);
	while(USART_GetFlagStatus(TransUSART, USART_FLAG_TC) == RESET);
}

void Serial_SendArray(uint8_t *Array, uint16_t Length)//发送数组
{
	uint16_t i;
	for (i = 0; i < Length; i ++)
	{
		Serial_SendByte(Array[i]);
	}
}

void Serial_SendString(char *String)//发送字符串
{
	uint8_t i;
	for (i = 0; String[i] != '\0'; i ++)
	{
		Serial_SendByte(String[i]);
	}
}

uint32_t Serial_Pow(uint32_t X, uint32_t Y)//返回x的y次方
{
	uint32_t Result = 1;
	while (Y --)
	{
		Result *= X;
	}
	return Result;
}

void Serial_SendNumber(int32_t Number, uint8_t Length)//发送十进制数字
{
	uint8_t i;
	//uint32_t Number1;
	if (Number >= 0)
	{
		Serial_SendString("+");
		Number = Number;
	}
	else
	{
		Serial_SendString("-");
		Number = -Number;
	}
	for (i = 0; i < Length; i ++)
	{
		Serial_SendByte(Number / Serial_Pow(10, Length - i - 1) % 10 + '0');
	}
}

int fputc(int ch, FILE *f)//重定向所需函数
{
	Serial_SendByte(ch);
	return ch;
}

void Serial_Printf(char *format, ...)//printf的重定向
{
	char String[100];
	va_list arg;
	va_start(arg, format);
	vsprintf(String, format, arg);
	va_end(arg);
	Serial_SendString(String);
}

uint8_t Serial_GetRxFlag(void)//获取接受中断信号
{
	if (Serial_RxFlag == 1)
	{
		Serial_RxFlag = 0;
		return 1;
	}
	return 0;
}

uint8_t Serial_GetRxData(void)//获取数据
{
	return Serial_RxData;
}

/* =========================
 *  WiFi 串口中断接收 API
 * ========================= */

/* 环形缓冲：可读字节数 */
uint16_t WifiSerial_Available(void)
{
	if (wifi_rx_head >= wifi_rx_tail)
	{
		return wifi_rx_head - wifi_rx_tail;
	}
	return WIFI_RX_BUF_SIZE - (wifi_rx_tail - wifi_rx_head);
}

/* 读取 1 字节；有数据返回1并写入 *data，无数据返回0 */
uint8_t WifiSerial_ReadByte(uint8_t *data)
{
	if (WifiSerial_Available() == 0)
	{
		return 0;
	}

	*data = wifi_rx_buf[wifi_rx_tail];
	wifi_rx_tail = (wifi_rx_tail + 1) % WIFI_RX_BUF_SIZE;
	return 1;
}

/* 读取一行（以 \n 或 \r 结束），返回长度；未读到行则返回0 */
uint16_t WifiSerial_ReadLine(uint8_t *buf, uint16_t max_len)
{
	uint16_t count = 0;
	uint8_t ch;

	while (count < max_len - 1 && WifiSerial_ReadByte(&ch))
	{
		buf[count++] = ch;
		if (ch == '\n' || ch == '\r')
		{
			break;
		}
	}

	if (count == 0)
	{
		return 0;
	}

	buf[count] = '\0';
	return count;
}

/* 清空 WiFi 接收环形缓冲 */
static void WifiSerial_ResetBuffer(void)
{
	wifi_rx_head = wifi_rx_tail;
	wifi_rx_overflow = 0;
}

/* 等待串口中出现指定字符串，超时返回0 */
static uint8_t WifiSerial_WaitFor(const char *keyword, uint32_t timeout_ms)
{
	char resp[WIFI_RX_BUF_SIZE] = {0};
	uint16_t idx = 0;
	uint32_t elapsed = 0;

	if (timeout_ms == 0)
	{
		timeout_ms = WIFI_AT_DEFAULT_TIMEOUT;
	}

	while (elapsed < timeout_ms)
	{
		uint8_t ch;
		while (WifiSerial_ReadByte(&ch))
		{
			if (idx < sizeof(resp) - 1)
			{
				resp[idx++] = (char)ch;
				resp[idx]   = '\0';
			}
		}

		if (keyword == NULL || strstr(resp, keyword) != NULL)
		{
			return 1;
		}

		delay_ms(5);
		elapsed += 5;
	}

	return (keyword == NULL) ? 0 : (strstr(resp, keyword) != NULL);
}

/* 发送 AT 指令并等待应答；返回0成功，非0失败 */
uint8_t Wifi_AT_SendCmd(const char *cmd, const char *ack, uint32_t timeout_ms)
{
	WifiSerial_ResetBuffer();
	WifiSerial_Printf("%s\r\n", cmd);

	if (ack == NULL)
	{
		return 0;
	}

	return WifiSerial_WaitFor(ack, timeout_ms) ? 0 : 1;
}

/* 通过 CIPSEND 发送二进制数据；返回0成功，1无 > 提示，2无 SEND OK */
uint8_t Wifi_TCP_Send(const uint8_t *buf, uint16_t len, uint32_t timeout_ms)
{
	char cmd[32];

	WifiSerial_ResetBuffer();
	sprintf(cmd, "AT+CIPSEND=%u", (unsigned int)len);
	WifiSerial_Printf("%s\r\n", cmd);

	if (WifiSerial_WaitFor(">", timeout_ms) == 0)
	{
		return 1;
	}

	WifiSerial_SendArray((uint8_t *)buf, len);

	if (WifiSerial_WaitFor("SEND OK", timeout_ms) == 0)
	{
		return 2;
	}

	return 0;
}



/* 连接 AP 并建立到上位机的 TCP 连接 */
uint8_t Wifi_Connect_AP_TCP(const char *ssid, const char *pwd, const char *host, uint16_t port)
{
	char cmd[96];

	Serial_Printf("Step 1: Testing ESP8266 with AT command...\r\n");
	if (Wifi_AT_SendCmd("AT", "OK", 2000))
	{
		Serial_Printf("ERROR: ESP8266 not responding to AT command\r\n");
		return 1;
	}
	Serial_Printf("SUCCESS: ESP8266 responding\r\n");


	Serial_Printf("Step 2: Configuring ESP8266 UART to 4608000 baud...\r\n");
	if (Wifi_AT_SendCmd("AT+UART=4608000,8,1,0,0", "OK", 2000))
	{
		Serial_Printf("ERROR: Failed to configure ESP8266 UART\r\n");
		return 1;
	}
	Serial_Printf("SUCCESS: ESP8266 UART configured, waiting 1 second...\r\n");
	delay_ms(1000); // 等待设置生效
	
	/* 重新配置STM32端USART6波特率以匹配ESP8266 */
	WifiSerial_ReconfigBaudrate(4608000);
	delay_ms(500); // 等待波特率切换完成

	Serial_Printf("Step 3: Setting WiFi mode to STA...\r\n");
	if (Wifi_AT_SendCmd("AT+CWMODE=1", "OK", 2000))
	{
		Serial_Printf("ERROR: Failed to set WiFi mode\r\n");
		return 1;
	}
	Serial_Printf("SUCCESS: WiFi mode set to STA\r\n");

	Serial_Printf("Step 4: Resetting ESP8266...\r\n");
	if (Wifi_AT_SendCmd("AT+RST", "ready", 5000))
	{
		Serial_Printf("ERROR: ESP8266 reset failed\r\n");
		return 1;
	}
	Serial_Printf("SUCCESS: ESP8266 reset complete, waiting 500ms...\r\n");
	delay_ms(500);

	Serial_Printf("Step 5: Connecting to WiFi SSID: %s\r\n", ssid);
	sprintf(cmd, "AT+CWJAP=\"%s\",\"%s\"", ssid, pwd);
	if (Wifi_AT_SendCmd(cmd, "WIFI GOT IP", 15000))
	{
		Serial_Printf("ERROR: Failed to connect to WiFi SSID: %s\r\n", ssid);
		return 2;
	}
	Serial_Printf("SUCCESS: Connected to WiFi: %s\r\n", ssid);

	Serial_Printf("Step 6: Setting TCP mode...\r\n");
	if (Wifi_AT_SendCmd("AT+CIPMODE=0", "OK", 2000))
	{
		Serial_Printf("ERROR: Failed to set TCP mode\r\n");
		return 1;
	}
	Serial_Printf("SUCCESS: TCP mode set\r\n");

	Serial_Printf("Step 7: Setting single connection mode...\r\n");
	if (Wifi_AT_SendCmd("AT+CIPMUX=0", "OK", 2000))
	{
		Serial_Printf("ERROR: Failed to set single connection mode\r\n");
		return 1;
	}
	Serial_Printf("SUCCESS: Single connection mode set\r\n");

	Serial_Printf("Step 8: Connecting to TCP server %s:%d...\r\n", host, port);
	sprintf(cmd, "AT+CIPSTART=\"TCP\",\"%s\",%u", host, (unsigned int)port);
	if (Wifi_AT_SendCmd(cmd, "OK", 10000))
	{
		Serial_Printf("ERROR: Failed to connect to TCP server %s:%d\r\n", host, port);
		return 3;
	}
	Serial_Printf("SUCCESS: TCP connection established to %s:%d\r\n", host, port);

	return 0;
}

/* 串口1 中断服务函数：保持原有接收行为 */
void USART1_IRQHandler(void)
{
	if (USART_GetITStatus(USART1, USART_IT_RXNE) == SET)	// 判断是否接收到数据
	{
		Serial_RxData = USART_ReceiveData(USART1);		// 读取接收到的数据
		Serial_RxFlag = 1;
		//Serial_GetRxFlag();							// 设置接收标志位（如需）
		//OSSemPost(Sem_Task_UR);						// 若有任务同步可在此恢复
		USART_ClearITPendingBit(USART1, USART_IT_RXNE);	// 清除接收中断标志位
	}
}

void USART6_IRQHandler(void)
{
	if (USART_GetITStatus(USART6, USART_IT_RXNE) == SET)//判断是否接收到数据
	{
		uint8_t data = USART_ReceiveData(USART6);//读取接收到的数据

		/* 写入环形缓冲 */
		uint16_t next_head = (wifi_rx_head + 1) % WIFI_RX_BUF_SIZE;
		if (next_head != wifi_rx_tail)	// 缓冲未满
		{
			wifi_rx_buf[wifi_rx_head] = data;
			wifi_rx_head = next_head;
		}
		else
		{
			wifi_rx_overflow = 1; // 溢出标记
		}

		/* 若仍使用旧接口，可复用全局数据与标志 */
		Serial_RxData = data;
		Serial_RxFlag = 1;

		USART_ClearITPendingBit(USART6, USART_IT_RXNE);//清除接收中断标志位
	}

}

//int SumCheck(){
//	U8 sumcheck = 0;
//	U8 addcheck = 0;
//	for(uint8_t i=0; i < (data_buf[3]+4); i++)
//	{
//	sumcheck += data_buf[i]; //从帧头开始，对每一字节进行求和，直到DATA区结束
//	addcheck += sumcheck; //每一字节的求和操作，进行一次sumcheck的累加
//	}
//	//如果计算出的sumcheck和addcheck和接收到的check数据相等，代表校验通过，反之数据有误
//	if(sumcheck == data_buf[data_buf[3]+4] && addcheck == data_buf[data_buf[3]+5])
//	return 1; //校验通过
//	else
//	return 0; //校验失败

//}

void compute_check(uint8_t *sumcheck, uint8_t *addcheck, uint8_t data_buf[19]){
	for(uint8_t i=0; i < (data_buf[3]+4); i++)
	{
	*sumcheck += data_buf[i]; //从帧头开始，对每一字节进行求和，直到DATA区结束
	*addcheck += *sumcheck; //每一字节的求和操作，进行一次sumcheck的累加
	}
}

/* =========================
 *  WiFi 串口(USART6) 发送接口
 * ========================= */

void WifiSerial_SendByte(uint8_t Byte)
{
	USART_SendData(USART6, Byte);
	while (USART_GetFlagStatus(USART6, USART_FLAG_TXE) == RESET);
	while (USART_GetFlagStatus(USART6, USART_FLAG_TC) == RESET);
}

void WifiSerial_SendArray(uint8_t *Array, uint16_t Length)
{
	for (uint16_t i = 0; i < Length; i++)
	{
		WifiSerial_SendByte(Array[i]);
	}
}

void WifiSerial_SendString(char *String)
{
	for (uint16_t i = 0; String[i] != '\0'; i++)
	{
		WifiSerial_SendByte((uint8_t)String[i]);
	}
}

void WifiSerial_Printf(char *format, ...)
{
	char String[128];
	va_list arg;
	va_start(arg, format);
	vsprintf(String, format, arg);
	va_end(arg);
	WifiSerial_SendString(String);
}

/*
 * WiFi 串口自检：
 *  - 通过 USART6 发送 "AT\r\n" 给 ESP8266
 *  - 把 ESP8266 返回的数据从串口1(USART1) 打印到上位机
 * 使用方法：在 main 里初始化 Serial_Init() 和 WifiSerial_Init() 之后调用本函数。
 */
void Wifi_Serial_SelfTest(void)
{
	// 行缓冲收满或遇到换行后再一次性打印，避免零碎字符插入提示语
	uint8_t line_buf[128];
	uint16_t idx = 0;

	delay_ms(2000);
	Serial_Printf("Wifi serial self-test...\r\n");
	WifiSerial_Printf("AT\r\n");

	while (1) {
		uint8_t ch;
		if (WifiSerial_ReadByte(&ch)) {

			// 换行或回车时输出已收集的一行
			if (ch == '\r' || ch == '\n') {
				if (idx > 0) {
					line_buf[idx] = '\0';
					Serial_Printf("%s\r\n", line_buf);
					idx = 0;
				}
			} else {
				// 普通字符：追加到行缓冲，溢出则截断并立即输出
				if (idx < sizeof(line_buf) - 1) {
					line_buf[idx++] = ch;
				} else {
					line_buf[idx] = '\0';
					Serial_Printf("%s\r\n", line_buf);
					idx = 0;
				}
			}
		}
	}
}
