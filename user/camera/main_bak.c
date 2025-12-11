#include "stm32f4xx.h"
#include "Delay.h"
#include "ov7670.h"
#include "sccb.h"
extern u8 ov_sta;	//在exit.c里定义
extern u8 ov_frame;	//在time.c里定义

//更新lcd显示

void camera_refresh_2(void)
{
	u32 j;
 	u16 color;

	if(ov_sta)//有帧中断更新？
	{
		


		
		// OV7670_RRST=0;				//复位读指针
		// OV7670_RCK_L;
		// OV7670_RCK_H;
		// OV7670_RCK_L;
		// OV7670_RRST=1;				//复位读指针结束
		// OV7670_RCK_H;

		// for(j=0;j<76800;j++)   //此种方式需要清楚tft内部显示方向控制寄存器值 速度较快
		// {
		// 	OV7670_RCK_L;
		// 	color=GPIOA->IDR&0XFF;	//读数据
		// 	OV7670_RCK_H; 
		// 	color<<=8;  
			
		// 	OV7670_RCK_L;
		// 	color|=GPIOA->IDR&0XFF;	//读数据
		// 	OV7670_RCK_H; 

		//}  
		EXTI_ClearITPendingBit(EXTI_Line8);//帧中断清零	
 		ov_sta=0;					//下一次扫描
		ov_frame++; 

	} 
}

//串口调试
void camera_refresh_1(void)
{
	u32 j;
	u8 data1,data2;

	// if(ov_sta)//有帧中断更新？
	// {
		
	// 	OV7670_RRST=0;				
	// 	OV7670_RCK_L;
	// 	OV7670_RCK_H;
	// 	OV7670_RCK_L;
	// 	OV7670_RRST=1;				
	// 	OV7670_RCK_H;
	
	// 	printf("%c", 0x01);			//山外调试助手数据帧头结构
	// 	printf("%c", 0xFE);
	// 	for(j=0;j<76800;j++)   
	// 	{
	// 		OV7670_RCK_L;
	// 		data1=GPIOA->IDR&0XFF;	
	// 		OV7670_RCK_H;  
			
			
			
	// 		OV7670_RCK_L;
	// 		data2 =GPIOA->IDR&0XFF;	
	// 		OV7670_RCK_H; 
			
	// 		// USART_SendData(USART1, data1);
	// 		// USART_SendData(USART1, data2);

	// 	}  
		
		//EXTI_ClearITPendingBit(EXTI_Line8);//清0帧中断标记
 		ov_sta=0;					//下一次扫描
		//ov_frame++; 
		
		printf("%c", 0xFE);
		printf("%c", 0x01);

	//} 
}
int main()
{
	
//	uart_init(115200);	//��ʼ������
	SystemInit();//��ʼ��RCC ����ϵͳ��ƵΪ72MHZ

#if 1
/*	
	while(1)
	{
		main_test(); 		//����������
		Test_Color();  		//��ˢ��������
		Test_FillRec();		//GUI���λ�ͼ����
		Test_Circle(); 		//GUI��Բ����
		Test_Triangle();    //GUI�����λ�ͼ����
		English_Font_test();//Ӣ������ʾ������
		Chinese_Font_test();//��������ʾ������
		Pic_test();			//ͼƬ��ʾʾ������
		Rotate_Test();   //��ת��ʾ����

	}
	
	LCD_RST_SET;
	main_test();
*/
	while(OV7670_Init())
	{
		delay_ms(200);
//		LCD_Fill(0,80,239,206,BLACK);
		delay_ms(200);
	}
	delay_ms(1500);	 
	

	// EXTI8_Init();	
	// OV7670_Effects_Set();
	// OV7670_CS=0;
	
	
	while(1){
		//main_test();
		camera_refresh();//������ʾ
	}
	
#endif	
	
#if 0
	while(OV7670_Init())
	{
		printf("OV7670 init failed");
	}
	
	delay_ms(1500); 
	
	EXTI8_Init();
	OV7670_Effects_Set();
	OV7670_CS=0;
	
	while(1)
	{
		camera_refresh_1();
	}
#endif	
}
