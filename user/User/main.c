#include "main.h"
#include "Serial.h"
#include "camera.h"
#include "ov7670.h"
#include "sccb.h"
#include "task.h"
#include <stdint.h>


extern int16_t  AX, AY, AZ, GX, GY, GZ, MX, MZ, MY;
extern volatile float q0,q1,q2,q3;
extern float q0Acc,q1Acc,q2Acc,q3Acc;//��ʼֵ����Ϊ1,0,0,0
extern float q0gyro,q1gyro,q2gyro,q3gyro;//��ʼֵ����Ϊ1,0,0,0
extern uint8_t ov_sta;               // OV7670 帧同步标志
OS_ERR errr;
float tmp2;
void SysTick_Init(void){
	//OS_CPU_SysTickInitFreq(84000000);
	
	// 配置PLL：HSI(8MHz) -> PLL(84MHz)
	RCC_PLLConfig(RCC_PLLSource_HSI, 8, 168, 4, 4);
	// 配置AHB/APB总线分频
	RCC_HCLKConfig(RCC_SYSCLK_Div1);
	RCC_PCLK1Config(RCC_HCLK_Div2);
	RCC_PCLK2Config(RCC_HCLK_Div1);
	RCC_PLLCmd(ENABLE);
	
	//设置flash
	FLASH->ACR |= FLASH_ACR_PRFTEN;
	FLASH->ACR |= FLASH_ACR_LATENCY_2WS;
	
	//使能系统时钟
	while(RCC_GetFlagStatus(RCC_FLAG_PLLRDY)!=SET);
	RCC_SYSCLKConfig(RCC_SYSCLKSource_PLLCLK);
	
	RCC_ClocksTypeDef RCC_Clocks;
	RCC_GetClocksFreq(&RCC_Clocks);
	SysTick_Config(RCC_Clocks.SYSCLK_Frequency/OS_TICKS_PER_SEC);
}
void Delay(__IO uint32_t nCount)
{
    for(; nCount != 0; nCount--);
}

void LED_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    // 使能GPIOA时钟
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
    
    // 配置PA5为推挽输出
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
    
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    // 初始状态：LED熄灭
    GPIO_ResetBits(GPIOA, GPIO_Pin_5);
}


int main(void)
{
		//调试需要加usb权限sudo chmod 666 /dev/bus/usb/001/002
		DELAY_Init(84);
		SysTick_Init();

		Serial_Init();
		Receicer_Init();
		GY86_Init();
		Motor_Init();
		Serial_Printf("ok");



    // while(1)
    // {
    //     // LED点亮（高电平）
    //     GPIO_SetBits(GPIOA, GPIO_Pin_5);
    //     delay_ms(10000);  // 延时
        
    //     // LED熄灭（低电平）
    //     GPIO_ResetBits(GPIOA, GPIO_Pin_5);
    //     delay_ms(10000);  // 延时

    // }
	
		//�����趨���

		// PWM_SetDuty1(270);
		// PWM_SetDuty2(270);
		// PWM_SetDuty3(270);
		// PWM_SetDuty4(270);
		// delay_ms(30000);	
	
		
		// PWM_SetDuty1(128);
		// PWM_SetDuty2(128);
		// PWM_SetDuty3(128);
		// PWM_SetDuty4(128);
		// delay_ms(10000);
//	
	
	
		//OS_CPU_SysTickInitFreq(84000000);
		OSInit();
		//OSTaskCreate((void *)Task_USART_test, (void *)	0, &USART_test[99], 9);
		q0=1;q1=0;q2=0;q3=0;
		initializePIDControllers();
		//插上串口后会出现pwm输入异常值的情况，
		OSTaskCreateExt((void *)Task_PID, (void *)0, &PID[PID_Task_Stack_size-1], 7, 7, &PID[0], PID_Task_Stack_size, (void *)0, OS_TASK_OPT_SAVE_FP | OS_TASK_OPT_STK_CHK | OS_TASK_OPT_STK_CLR);
		OSTaskCreateExt((void *)Task_BT, (void *)0, &BT[BT_Task_Stack_size-1], 8, 8, &BT[0], BT_Task_Stack_size, (void *)0, OS_TASK_OPT_SAVE_FP | OS_TASK_OPT_STK_CHK | OS_TASK_OPT_STK_CLR);
		OSTaskCreateExt((void *)Task_PoseCalcu, (void *)0, &PoseCalcu[PoseCalcu_Task_Stack_size-1], 6, 6, &PoseCalcu[0], PoseCalcu_Task_Stack_size, (void *)0, OS_TASK_OPT_SAVE_FP | OS_TASK_OPT_STK_CHK | OS_TASK_OPT_STK_CLR);
		OSTaskCreateExt((void *)Task_PWM_Signal_Check, (void *)0, &PWM_Check[PWM_Check_Task_Stack_size-1], 5, 5, &PWM_Check[0], PWM_Check_Task_Stack_size, (void *)0, OS_TASK_OPT_SAVE_FP | OS_TASK_OPT_STK_CHK | OS_TASK_OPT_STK_CLR);

		OSTaskNameSet(5, (INT8U *)"PWM_Signal_Check", &errr);
		OSTaskNameSet(7, (INT8U *)"PID", &errr);
		OSTaskNameSet(8, (INT8U *)"BT", &errr);
		OSTaskNameSet(6, (INT8U *)"PoseCalcu", &errr);

		OS_TRACE_INIT();
		OSStart();


}




	
	
//	OLED_Init();
//	GY86_Init();
//	Serial_Init();
//	PWM_Init();
//	Receicer_Init();

//	//�����趨���
//		TIM_SetCompare1(TIM3, 100);
//		PWM_SetDuty1(10);
//		PWM_SetDuty2(10);
//		PWM_SetDuty3(10);
//		PWM_SetDuty4(10);
//		Delay_s(3);
//		
//		PWM_SetDuty1(5);
//		PWM_SetDuty2(5);
//		PWM_SetDuty3(5);
//		PWM_SetDuty4(5);


	


//void LED_Init(){
//	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB ,ENABLE);
//	
//	GPIO_InitTypeDef GPIO_InitStructure;
//	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
//	GPIO_InitStructure.GPIO_OType = GPIO_OType_OD;
//	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4 ;
//	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
//	GPIO_InitStructure.GPIO_Speed = GPIO_High_Speed;
//	GPIO_Init(GPIOB , &GPIO_InitStructure);
//}
//void LED_ON(){
//	GPIO_SetBits(GPIOB, GPIO_Pin_4);
//}
//void LED_OFF(){
//	GPIO_ResetBits(GPIOB, GPIO_Pin_4);
//}

//Systick_Config  OSTimeDly SystemCoreClock OS_TICKS_PER_SEC	OS_TaskIdle
