#include "Serial.h"
#include "main.h"
#include <string.h>

uint16_t Serial_RxData;
uint8_t Serial_RxFlag;

extern	OS_EVENT *Sem_Task_UR;
extern	OS_ERR err;

/* 默认串口仍使用 USART1，保留给调试/蓝牙等 */
#define TransUSART USART1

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
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
	NVIC_Init(&NVIC_InitStructure);

	USART_Cmd(USART1, ENABLE);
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

void compute_check(uint8_t *sumcheck, uint8_t *addcheck, uint8_t data_buf[19]){
	for(uint8_t i=0; i < (data_buf[3]+4); i++)
	{
	*sumcheck += data_buf[i]; //从帧头开始，对每一字节进行求和，直到DATA区结束
	*addcheck += *sumcheck; //每一字节的求和操作，进行一次sumcheck的累加
	}
}

/* 串口1 中断服务函数：保持原有接收行为 */
void USART1_IRQHandler(void)
{
	OS_CPU_SR  cpu_sr = 0u;
	OS_ENTER_CRITICAL();
	OSIntEnter();	
	if (USART_GetITStatus(USART1, USART_IT_RXNE) == SET)	// 判断是否接收到数据
	{
		Serial_RxData = USART_ReceiveData(USART1);		// 读取接收到的数据
		Serial_RxFlag = 1;
		//Serial_GetRxFlag();							// 设置接收标志位（如需）
		//OSSemPost(Sem_Task_UR);						// 若有任务同步可在此恢复
		USART_ClearITPendingBit(USART1, USART_IT_RXNE);	// 清除接收中断标志位
	}
	OSIntExit();
	OS_EXIT_CRITICAL();
}

