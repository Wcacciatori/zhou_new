
#include "wifi.h"
#include "Serial.h"
#include "main.h"

/* WiFi 串口中断接收缓冲 - 实际定义 */
volatile uint8_t  wifi_rx_buf[WIFI_RX_BUF_SIZE];
volatile uint16_t wifi_rx_head = 0;
volatile uint16_t wifi_rx_tail = 0;
volatile uint8_t  wifi_rx_overflow = 0;

extern OS_EVENT *Sem_Task_UR;
extern OS_ERR err;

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
	USART_InitStructure.USART_BaudRate            = 230400;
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
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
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
	uint32_t baudrates[] = {115200, 9600, 57600, 76800, 230400, 4608000, 921600};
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
    		Serial_Printf("change to 230400\r\n");
			if (Wifi_AT_SendCmd("AT+UART=230400,8,1,0,0", "OK", 50))
			{
				Serial_Printf("ERROR: Failed to set WiFi 波特率\r\n");
				return 0;
			}
			Serial_Printf("SUCCESS: WiFi mode set to STA\r\n");
			WifiSerial_ReconfigBaudrate(230400);
			return 1; // 成功检测到波特率
		}
	}
	
	Serial_Printf("ERROR: Failed to auto-detect ESP8266 baudrate\r\n");
	return 0; // 检测失败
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

/* WiFi连接函数*/
uint8_t Wifi_Connect_AP_TCP(const char *ssid, const char *pwd, const char *host, uint16_t port)
{
    char cmd[96];
    
    Serial_Printf("=== WiFi Connection (Simplified) ===\r\n");
    
    // Step 1: 测试ESP8266
    Serial_Printf("Step 1: Testing ESP8266...\r\n");
    if (Wifi_AT_SendCmd("AT", "OK", 2000))
    {
        Serial_Printf("ERROR: ESP8266 not responding\r\n");
        return 1;
    }
    Serial_Printf("SUCCESS: ESP8266 responding\r\n");
    
    // Step 2: 设置WiFi模式为STA
    Serial_Printf("Step 2: Setting WiFi mode to STA...\r\n");
    if (Wifi_AT_SendCmd("AT+CWMODE=1", "OK", 50))
    {
        Serial_Printf("ERROR: Failed to set WiFi mode\r\n");
        return 1;
    }
    Serial_Printf("SUCCESS: WiFi mode set to STA\r\n");
    
    
	//Step 2.5: 重启生效
	Serial_Printf("Step 2.5: reset\r\n");
	if (Wifi_AT_SendCmd("AT+RST", "OK", 20)){
		Serial_Printf("ERROR: Failed to reset\r\n");
        return 1;
	}
	Serial_Printf("SUCCESS: WiFi reset\r\n");
	delay_ms(50000); // 等待模式设置生效


	/* 新增：扫描可用WiFi网络 */
	Serial_Printf("Step 2.9: Scanning for available WiFi networks...\r\n");
	WifiSerial_ResetBuffer();
	WifiSerial_Printf("AT+CWLAP\r\n");
	
	/* 解析WiFi扫描结果 */
	char scan_resp[512] = {0};
	uint16_t scan_idx = 0;
	uint32_t scan_elapsed = 0;
	while (scan_elapsed < 10000)
	{
		uint8_t ch;
		while (WifiSerial_ReadByte(&ch) && scan_idx < sizeof(scan_resp) - 1)
		{
			scan_resp[scan_idx++] = (char)ch;
			scan_resp[scan_idx] = '\0';
		}
		Serial_Printf("%s\r\n", scan_resp);
		/* 检测扫描完成 */
		if (strstr(scan_resp, "OK") != NULL)
		{
			Serial_Printf("WiFi Scan Results:\r\n");
			Serial_Printf("%s\r\n", scan_resp);
			
			/* 查找目标SSID */
			if (strstr(scan_resp, ssid) != NULL)
			{
				Serial_Printf("INFO: Target SSID '%s' found in scan results\r\n", ssid);
			}
			else
			{
				Serial_Printf("WARNING: Target SSID '%s' NOT found in scan results\r\n", ssid);
				Serial_Printf("INFO: Available networks: %s\r\n", scan_resp);
			}
			break;
		}
		
		delay_ms(100);
		scan_elapsed += 100;
	}



    // Step 3: 直接连接WiFi
    Serial_Printf("Step 3: Connecting to WiFi: %s\r\n", ssid);
    sprintf(cmd, "AT+CWJAP=\"%s\",\"%s\"", ssid, pwd);
    if (Wifi_AT_SendCmd(cmd, "OK", 10000))
    {
        Serial_Printf("ERROR: Failed to connect to WiFi\r\n");
        // 尝试获取具体错误信息



        Wifi_AT_SendCmd("AT+CIPSTATUS", "OK", 2000);
        return 2;
    }
    Serial_Printf("SUCCESS: WiFi connected!\r\n");
    
    // Step 4: 获取IP地址（参考wifista.c）
    Serial_Printf("Step 4: Getting IP configuration...\r\n");
    if (Wifi_AT_SendCmd("AT+CIFSR", "OK", 2000) == 0)
    {
        Serial_Printf("SUCCESS: IP configuration retrieved\r\n");
    }
    
    // Step 5: 连接TCP服务器（参考wifista.c）
    Serial_Printf("Step 5: Connecting to TCP server %s:%d...\r\n", host, port);
    sprintf(cmd, "AT+CIPSTART=\"TCP\",\"%s\",%u", host, (unsigned int)port);
    if (Wifi_AT_SendCmd(cmd, "OK", 10000))
    {
        Serial_Printf("ERROR: Failed to connect to TCP server\r\n");
        return 3;
    }
    Serial_Printf("SUCCESS: TCP connection established\r\n");
    
    Serial_Printf("=== WiFi Connection Complete ===\r\n");
    return 0;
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
接收串口1的数据（AT指令），转发给串口6.接收串口6的消息（AT应答消息）转发给串口1
 * 使用方法：在 main 里初始化 Serial_Init() 和 WifiSerial_Init() 之后调用本函数。
 */
void Wifi_Serial_SelfTest(void)
{
    uint8_t byte_data;
    
    Serial_Printf("\r\n");
    Serial_Printf("===========================================\r\n");
    Serial_Printf("    WiFi与蓝牙串口互传模式 (USART1 <-> USART6)\r\n");
    Serial_Printf("===========================================\r\n");
    Serial_Printf("使用方法：\r\n");
    Serial_Printf("- 通过串口助手发送区输入AT指令\r\n");
    Serial_Printf("- 指令将直接透传到ESP8266(USART6)\r\n");
    Serial_Printf("- ESP8266响应将在接收区显示\r\n");
    Serial_Printf("- 输入 'EXIT' 可退出此模式\r\n");
    Serial_Printf("===========================================\r\n");
    Serial_Printf("互传模式已启动...\r\n");

    while (1) {
        // 检查串口1(蓝牙/调试)是否有数据接收
        if (Serial_GetRxFlag()) {
            byte_data = Serial_GetRxData();
            
            // 将串口1数据转发到串口6(WiFi)
            WifiSerial_SendByte(byte_data);
            
            // 检查是否收到退出命令'EXIT'
            static char exit_buffer[5] = {0};
            static uint8_t exit_index = 0;
            
            // 循环移位保存最近4个字符
            for(int i = 0; i < 4; i++) {
                exit_buffer[i] = exit_buffer[i+1];
            }
            exit_buffer[4] = '\0';
            exit_buffer[3] = byte_data;
            
            // 检查是否匹配"EXIT"
            if(strcmp(exit_buffer, "EXIT") == 0) {
                Serial_Printf("\r\n退出WiFi与蓝牙互传模式\r\n");
                break;
            }
        }
        
        // 检查串口6(WiFi)是否有数据接收
        if (WifiSerial_ReadByte(&byte_data)) {
            // 将串口6数据转发到串口1(蓝牙/调试)
            Serial_SendByte(byte_data);
        }
    }
}

/* 串口6 中断服务函数：专门处理WiFi模块数据接收 */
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
		// Serial_RxData = data;
		// Serial_RxFlag = 1;

		USART_ClearITPendingBit(USART6, USART_IT_RXNE);//清除接收中断标志位
	}
}

void compute_check(uint8_t *sumcheck, uint8_t *addcheck, uint8_t data_buf[19]){
	for(uint8_t i=0; i < (data_buf[3]+4); i++)
	{
	*sumcheck += data_buf[i]; //从帧头开始，对每一字节进行求和，直到DATA区结束
	*addcheck += *sumcheck; //每一字节的求和操作，进行一次sumcheck的累加
	}
}
