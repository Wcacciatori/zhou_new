#include "stm32f4xx_gpio.h"
#include "stm32f4xx_rcc.h"
#include "sys.h"
#include "ov7670.h"
#include "ov7670cfg.h"
//#include "timer.h"	  
#include "Delay.h"
#include "sccb.h"	
// #include "exti.h"
#include <stdint.h>

uint8_t OV7670_Init(void)
{
	uint8_t temp;
	uint16_t i=0;	  
 	GPIO_InitTypeDef  GPIO_InitStructure;
 	//RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA|RCC_APB2Periph_AFIO, ENABLE);	 
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
	// RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);    

 
	GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_8; 				 //PA8 - VSY 输入，上拉
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
 	GPIO_Init(GPIOA, &GPIO_InitStructure);
	GPIO_SetBits(GPIOA,GPIO_Pin_8);

	SYSCFG_EXTILineConfig(EXTI_PortSourceGPIOA, EXTI_PinSource8);
	
	EXTI_InitTypeDef EXTI_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	 	   	 
	EXTI_InitStructure.EXTI_Line = EXTI_Line8;
	EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;	
	EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;
	EXTI_InitStructure.EXTI_LineCmd = ENABLE;
	EXTI_Init(&EXTI_InitStructure);		
		
	NVIC_InitStructure.NVIC_IRQChannel = EXTI9_5_IRQn;			//是能外部中断8所在的通道
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;	
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;					
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;								
	NVIC_Init(&NVIC_InitStructure);  	  
			
 	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_14;				 // PA14 - WR
 	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT; 		
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
 	GPIO_Init(GPIOA, &GPIO_InitStructure);
 	GPIO_SetBits(GPIOA,GPIO_Pin_14);
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;				 // PA11 - RCK
 	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT; 		
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
 	GPIO_Init(GPIOA, &GPIO_InitStructure);
 	GPIO_SetBits(GPIOA,GPIO_Pin_11);	
	
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_2 | GPIO_Pin_3 |
                                  GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_6 | GPIO_Pin_7;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
 	GPIO_Init(GPIOA, &GPIO_InitStructure);
	 
	
	GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_15;  // PA15 - OE
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
 	GPIO_Init(GPIOA, &GPIO_InitStructure);
	GPIO_SetBits(GPIOA,GPIO_Pin_15);
	
	GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_0|GPIO_Pin_1;  // PC1 - RRST PC0 - WRST
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
 	GPIO_Init(GPIOC, &GPIO_InitStructure);
	GPIO_SetBits(GPIOC,GPIO_Pin_0|GPIO_Pin_1);
	
 	SCCB_Init();        		
 	if(SCCB_WR_Reg(0x12,0x80))return 1;	
	delay_ms(50);  
	//读取型号
 	temp=SCCB_RD_Reg(0x0b);  
	//printf("TEMP1 = %u\r\n",temp);		
	if(temp!=0x73)return 2;  
 	temp=SCCB_RD_Reg(0x0a);  
	//printf("TEMP2 = %u\r\n",temp);		
	if(temp!=0x76)return 2;
	//初始化序列
	for(i=0;i<sizeof(ov7670_init_reg_tbl)/sizeof(ov7670_init_reg_tbl[0]);i++)
	{
	   	SCCB_WR_Reg(ov7670_init_reg_tbl[i][0],ov7670_init_reg_tbl[i][1]);
  	}
	
	//printf("ov7670 init ok\r\n");
   	return 0x00; 	//ok
} 
//OV7670功能设置
//白平衡设置
//0: 自动
//1: 太阳sunny
//2, 阴天cloudy
//3, 办公室office
//4, 家里home
void OV7670_Light_Mode(uint8_t mode)
{
	uint8_t reg13val=0XE7;//默认自动白平衡	
	uint8_t reg01val=0;
	uint8_t reg02val=0;
	switch(mode)
	{
		case 1://sunny
			reg13val=0XE5;
			reg01val=0X5A;
			reg02val=0X5C;
			break;	
		case 2://cloudy
			reg13val=0XE5;
			reg01val=0X58;
			reg02val=0X60;
			break;	
		case 3://office
			reg13val=0XE5;
			reg01val=0X84;
			reg02val=0X4c;
			break;	
		case 4://home
			reg13val=0XE5;
			reg01val=0X96;
			reg02val=0X40;
			break;	
	}
	SCCB_WR_Reg(0X13,reg13val);//COM8配置
	SCCB_WR_Reg(0X01,reg01val);//AWB蓝色通道增益
	SCCB_WR_Reg(0X02,reg02val);//AWB红色通道增益
}				  
//色度设置
//0:-2
//1:-1
//2,0
//3,1
//4,2
void OV7670_Color_Saturation(uint8_t sat)
{
	uint8_t reg4f5054val=0X80;//默认不调节
 	uint8_t reg52val=0X22;
	uint8_t reg53val=0X5E;
 	switch(sat)
	{
		case 0://-2
			reg4f5054val=0X40;  	 
			reg52val=0X11;
			reg53val=0X2F;	 	 
			break;	
		case 1://-1
			reg4f5054val=0X66;	    
			reg52val=0X1B;
			reg53val=0X4B;	  
			break;	
		case 3://1
			reg4f5054val=0X99;	   
			reg52val=0X28;
			reg53val=0X71;	   
			break;	
		case 4://2
			reg4f5054val=0XC0;	   
			reg52val=0X33;
			reg53val=0X8D;	   
			break;	
	}
	SCCB_WR_Reg(0x4F, reg4f5054val);  // 色彩矩阵系数1
	SCCB_WR_Reg(0x50, reg4f5054val);  // 色彩矩阵系数2
	SCCB_WR_Reg(0x51, 0x00);          // 色彩矩阵系数3
	SCCB_WR_Reg(0x52, reg52val);      // 色彩矩阵系数4
	SCCB_WR_Reg(0x53, reg53val);      // 色彩矩阵系数5
	SCCB_WR_Reg(0x54, reg4f5054val);  // 色彩矩阵系数6
	SCCB_WR_Reg(0x58, 0x9E);          // MTXS
}
//亮度设置
//0:-2
//1:-1
//2,0
//3,1
//4,2
void OV7670_Brightness(uint8_t bright)
{
	uint8_t reg55val=0X00;//默认bright=2
  	switch(bright)
	{
		case 0://-2
			reg55val=0XB0;	 	 
			break;	
		case 1://-1
			reg55val=0X98;	 	 
			break;	
		case 3://1
			reg55val=0X18;	 	 
			break;	
		case 4://2
			reg55val=0X30;	 	 
			break;	
	}
	SCCB_WR_Reg(0X55,reg55val);	//亮度调节
}
//对比度设置
//0:-2
//1:-1
//2,0
//3,1
//4,2
void OV7670_Contrast(uint8_t contrast)
{
	uint8_t reg56val=0X40;//默认contrast=2
  	switch(contrast)
	{
		case 0://-2
			reg56val=0X30;	 	 
			break;	
		case 1://-1
			reg56val=0X38;	 	 
			break;	
		case 3://1
			reg56val=0X50;	 	 
			break;	
		case 4://2
			reg56val=0X60;	 	 
			break;	
	}
	SCCB_WR_Reg(0X56, reg56val);  // 对比度调节
}

// 特效设置
// 0: 普通模式
// 1: 负片
// 2: 黑白
// 3: 偏红色
// 4: 偏绿色
// 5: 偏蓝色
// 6: 复古	    
void OV7670_Special_Effects(uint8_t eft)
{
	uint8_t reg3aval=0X04;// 默认为普通模式
	uint8_t reg67val=0XC0;
	uint8_t reg68val=0X80;
	switch(eft)
	{
		case 1://负片
			reg3aval=0X24;
			reg67val=0X80;
			reg68val=0X80;
			break;	
		case 2://黑白
			reg3aval=0X14;
			reg67val=0X80;
			reg68val=0X80;
			break;	
		case 3://偏红色
			reg3aval=0X14;
			reg67val=0Xc0;
			reg68val=0X80;
			break;	
		case 4://偏绿色
			reg3aval=0X14;
			reg67val=0X40;
			reg68val=0X40;
			break;	
		case 5://偏蓝色
			reg3aval=0X14;
			reg67val=0X80;
			reg68val=0XC0;
			break;	
		case 6://复古
			reg3aval=0X14;
			reg67val=0XA0;
			reg68val=0X40;
			break;	 
	}
	SCCB_WR_Reg(0x3A, reg3aval);  // TSLB设置
	SCCB_WR_Reg(0x68, reg67val);  // MANU, 手动U值
	SCCB_WR_Reg(0x67, reg68val);  // MANV, 手动V值
}	
// 设置图像输出窗口
// 对QVGA设置。
void OV7670_Window_Set(uint16_t sx, uint16_t sy, uint16_t width, uint16_t height)
{
    uint16_t endx;
    uint16_t endy;
    u8 temp;
    
    endx = sx + width * 2;   // V*2
    endy = sy + height * 2;
    if(endy > 784) endy -= 784;
    
    temp = SCCB_RD_Reg(0X03);     // 读取Vref之前的值
    temp &= 0XF0;
    temp |= ((endx & 0X03) << 2) | (sx & 0X03);
    SCCB_WR_Reg(0X03, temp);     // 设置Vref的start和end的最低2位
    
    SCCB_WR_Reg(0X19, sx >> 2);  // 设置Vref的start高8位
    SCCB_WR_Reg(0X1A, endx >> 2); // 设置Vref的end的高8位
    
    temp = SCCB_RD_Reg(0X32);     // 读取Href之前的值
    temp &= 0XC0;
    temp |= ((endy & 0X07) << 3) | (sy & 0X07);
    SCCB_WR_Reg(0X17, sy >> 3);   // 设置Href的start高8位
    SCCB_WR_Reg(0X18, endy >> 3); // 设置Href的end的高8位
}

 
 void OV7670_Effects_Set(void)
 {
	uint8_t lightmode=0,effect=0;
	s8 saturation=4,brightness=0,contrast=0;

 	OV7670_Light_Mode(lightmode);
	OV7670_Color_Saturation(saturation);
	OV7670_Brightness(brightness);
	OV7670_Contrast(contrast);
	OV7670_Special_Effects(effect);
	//OV7670_Window_Set(184,10,320,240);//设置窗口  320*240 宽*高
	OV7670_Window_Set(12,176,240,320);//设置窗口
 }

void OV7670_WRST_Set(uint8_t state)
{
    if(state)
        GPIO_SetBits(GPIOC, GPIO_Pin_0);
    else
        GPIO_ResetBits(GPIOC, GPIO_Pin_0);
}

void OV7670_WREN_Set(uint8_t state)
{
    if(state)
        GPIO_SetBits(GPIOA, GPIO_Pin_14);  // 注意：原代码中是PA14而不是PB12
    else
        GPIO_ResetBits(GPIOA, GPIO_Pin_14);
}

void OV7670_RCK_Set(uint8_t state)
{
    if(state)
        GPIO_SetBits(GPIOA, GPIO_Pin_11);
    else
        GPIO_ResetBits(GPIOA, GPIO_Pin_11);
}

void OV7670_RRST_Set(uint8_t state)
{
    if(state)
        GPIO_SetBits(GPIOC, GPIO_Pin_1);
    else
        GPIO_ResetBits(GPIOC, GPIO_Pin_1);
}

//两个rck周期完成读指针复位
void OV7670_ReadReset(void)
{
	OV7670_RRST_Set(0);
    OV7670_RCK_Set(0);
    OV7670_RCK_Set(1);
	OV7670_RCK_Set(0);
	OV7670_RRST_Set(1);
	OV7670_RCK_Set(1);
}

void OV7670_CS_Set(uint8_t state) //片选信号，也叫OE信号(输出使能)
{
    if(state)
        GPIO_SetBits(GPIOA, GPIO_Pin_15);
    else
        GPIO_ResetBits(GPIOA, GPIO_Pin_15);
}

uint8_t OV7670_DATA_Read(void)
{
    return (GPIOA->IDR & 0x00FF);
}


uint8_t ov_sta;	//帧中断标记

void EXTI9_5_IRQHandler(void)
{		 		
	if(EXTI_GetITStatus(EXTI_Line8)==SET)	//是8线的中断
	{      
		OV7670_WRST_Set(0);	//复位写指针  		 
		OV7670_WRST_Set(1);	
		OV7670_WREN_Set(1);	//允许写入fifo
		ov_sta++;		//帧中断+1
	}
	EXTI_ClearITPendingBit(EXTI_Line8);  //清楚外部中断8挂起位					  
} 





