#ifndef _OV7670_H
#define _OV7670_H
#include "sys.h"
#include "sccb.h"

 
// #define OV7670_VSYNC  	PAin(8)			//ͬ���źż��IO
// #define OV7670_WRST		PBout(0)		//дָ�븴λ 
// #define OV7670_WREN		PBout(12)		//д��FIFOʹ��
// #define OV7670_RCK_H	GPIO_SetBits(GPIOA, GPIO_Pin_11)//���ö�����ʱ�Ӹߵ�ƽ
// #define OV7670_RCK_L	GPIO_ResetBits(GPIOA, GPIO_Pin_11)//���ö�����ʱ�ӵ͵�ƽ
// #define OV7670_RRST		PBout(1)  		//��ָ�븴λ
// #define OV7670_CS		PAout(15)  		//Ƭѡ�ź�(OE)


// #define OV7670_DATA   GPIOA->IDR&0x00FF  					//��������˿�
/////////////////////////////////////////									
	    				 
uint8_t   OV7670_Init(void);		  	   		 
void OV7670_Light_Mode(uint8_t mode);
void OV7670_Color_Saturation(uint8_t sat);
void OV7670_Brightness(uint8_t bright);
void OV7670_Contrast(uint8_t contrast);
void OV7670_Special_Effects(uint8_t eft);
void OV7670_Window_Set(uint16_t sx,uint16_t sy,uint16_t width,uint16_t height);
void OV7670_Effects_Set(void);

void OV7670_ReadReset(void);
void OV7670_WRST_Set(uint8_t state);
void OV7670_WREN_Set(uint8_t state);
void OV7670_RCK_Set(uint8_t state);
void OV7670_RRST_Set(uint8_t state);
void OV7670_CS_Set(uint8_t state);
uint8_t OV7670_VSYNC_Read(void);
uint8_t OV7670_DATA_Read(void);

#endif





















