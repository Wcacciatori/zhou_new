#include "sys.h"
#include "sccb.h"
#include "Delay.h"
#include "stm32f4xx.h"                  // Device header
#include "stm32f4xx_rcc.h"
#include "stm32f4xx_gpio.h"
#include "Delay.h"
#include <stdint.h>

//sda就是siod
void SCCB_W_SDA(uint8_t BitValue)
{
	GPIO_WriteBit(GPIOB, GPIO_Pin_4, BitValue);
	delay_us(10);
}

uint8_t SCCB_R_SDA(void)
{
	uint8_t BitValue;
	BitValue = GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_4);
	delay_us(10);
	return BitValue;
}

void SCCB_W_SCL(uint8_t BitValue){
	GPIO_WriteBit(GPIOB, GPIO_Pin_10, BitValue);
	delay_us(10);
}

//初始化SCCB接口
//CHECK OK
//重写完成
void SCCB_Init(void)
{			
 	GPIO_InitTypeDef  GPIO_InitStructure;
 	
 	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);	 
	
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4;				 
 	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT; 	
	GPIO_InitStructure.GPIO_OType = GPIO_OType_OD;	
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
 	GPIO_Init(GPIOB, &GPIO_InitStructure);
 	GPIO_SetBits(GPIOB,GPIO_Pin_4);						

	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;				
 	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT; 	
	GPIO_InitStructure.GPIO_OType = GPIO_OType_OD;	 
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
 	GPIO_Init(GPIOB, &GPIO_InitStructure);
 	GPIO_SetBits(GPIOB,GPIO_Pin_10);						 
 
}			 

//SCCB起始信号
//时钟为高的时候，数据线从高到低，为sccb起始信号
//在激活状态下，sda和scl均为低电平
void SCCB_Start(void)
{
    SCCB_W_SDA(1);     //数据线高电平
    SCCB_W_SCL(1);	    //在时钟线高的时候数据线由高到低
    SCCB_W_SDA(0);
    SCCB_W_SCL(0);	    //数据线恢复低电平 
}

//SCCB停止信号
//当时钟为高的时候,数据线的低到高,为SCCB停止信号
//空闲状况下,SDA,SCL均为高电平
void SCCB_Stop(void)
{
    SCCB_W_SDA(0);
    SCCB_W_SCL(1);
    SCCB_W_SDA(1);	
}  
//产生NA信号
void SCCB_No_Ack(void)
{
	SCCB_W_SDA(1);
	SCCB_W_SCL(1);
	SCCB_W_SCL(0);
	SCCB_W_SDA(0);
}
//SCCB,写入一个字节
//返回值:0,成功;1,失败.
uint8_t SCCB_WR_Byte(uint8_t dat)
{
	uint8_t j,res=0;	 
	for(j=0;j<8;j++) //循环8次发送数据
	{
		SCCB_W_SDA(dat&(0x80>>j));
		SCCB_W_SCL(1);
		SCCB_W_SCL(0);   
	}			 
	SCCB_W_SCL(1);			//保持第九位的传输
	SCCB_W_SCL(0); 	 
	return res;  
}	 
//SCCB 读取一个字节
//在SCL的上升沿,数据锁存
//返回值:读到的数据
uint8_t SCCB_RD_Byte(void)
{
	uint8_t temp=0,j;    
	for(j=0;j<8;j++) 	//循环8次接收数据
	{		     	  
		SCCB_W_SCL(1);
		if(SCCB_R_SDA())temp|=(0x80>>j);   
		SCCB_W_SCL(0); 	 
	}	
	return temp;
} 							    
//写寄存器
//返回值:0,成功;1,失败.
uint8_t SCCB_WR_Reg(uint8_t reg,uint8_t data)
{
	uint8_t res=0;
	SCCB_Start(); 					//启动SCCB传输
	if(SCCB_WR_Byte(SCCB_ID))res=1;	//写器件ID  
  	if(SCCB_WR_Byte(reg))res=1;		//写寄存器地址
  	if(SCCB_WR_Byte(data))res=1; 	//写数据
  	SCCB_Stop();	  
  	return	res;
}		  					    
//读寄存器
//返回值:读到的寄存器值
uint8_t SCCB_RD_Reg(uint8_t reg)
{
	uint8_t val=0;
	SCCB_Start(); 				//启动SCCB传输
	SCCB_WR_Byte(SCCB_ID);		//写器件ID
  	SCCB_WR_Byte(reg);			//写寄存器地址
	SCCB_Stop();   
	//设置寄存器地址后，才是读
	SCCB_Start();
	SCCB_WR_Byte(SCCB_ID + 0X01);	//发送读命令（ID+1）
  	val=SCCB_RD_Byte();		 	//读取数据
  	SCCB_No_Ack();
  	SCCB_Stop();
  	return val;
}















