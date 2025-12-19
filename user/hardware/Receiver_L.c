#include "Receiver_L.h"
#include "Serial.h"
#include "main.h"                  // Device header
#include <stdint.h>

extern uint16_t pwm_IN[4];
uint16_t Receicer_lock = 0;
uint8_t TIM2_CAPTURE_STA[4];
uint16_t TIM2_CAPTURE_VAL[4][2];
uint8_t TIM4_CAPTURE_STA[4];
uint16_t TIM4_CAPTURE_VAL[4][2];

uint32_t last_pwm_update_time[4] = {0};  // 记录每个通道最后更新时间
uint8_t pwm_signal_valid[4] = {0};       // 标记信号是否有效

void	ICTIM2_Init();
void	ICTIM4_Init();

void Receicer_Init(){
	ICTIM2_Init();
	ICTIM4_Init();
	memset(TIM2_CAPTURE_STA,0,sizeof(TIM2_CAPTURE_STA));
	memset(TIM4_CAPTURE_STA,0,sizeof(TIM4_CAPTURE_STA));
	memset(TIM2_CAPTURE_VAL,0,sizeof(TIM2_CAPTURE_VAL));
	memset(TIM4_CAPTURE_VAL,0,sizeof(TIM4_CAPTURE_VAL));

}


void ICTIM2_Init(void){
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA,ENABLE);
	//RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB,ENABLE);
  
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource0,GPIO_AF_TIM2);	
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource1,GPIO_AF_TIM2);	
	// GPIO_PinAFConfig(GPIOA,GPIO_PinSource2,GPIO_AF_TIM2);	
	// GPIO_PinAFConfig(GPIOA,GPIO_PinSource3,GPIO_AF_TIM2);	


	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;	
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
  
	// GPIO_InitTypeDef GPIO_InitStructure1;
	// GPIO_InitStructure1.GPIO_Mode = GPIO_Mode_AF;	
	// GPIO_InitStructure1.GPIO_PuPd = GPIO_PuPd_NOPULL;
	// GPIO_InitStructure1.GPIO_Pin = GPIO_Pin_10;
	// GPIO_InitStructure1.GPIO_Speed = GPIO_Speed_100MHz;
	// GPIO_Init(GPIOB, &GPIO_InitStructure1);

	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
	TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseInitStructure.TIM_Period = 20000-1;//arr
	TIM_TimeBaseInitStructure.TIM_Prescaler = 84-1;//psc
	TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 0;
	TIM_TimeBaseInit(TIM2,&TIM_TimeBaseInitStructure);

 
	TIM_ICInitTypeDef TIM_ICInitStructure;
	TIM_ICInitStructure.TIM_Channel = TIM_Channel_1;
	TIM_ICInitStructure.TIM_ICFilter = 0x0F;
	TIM_ICInitStructure.TIM_ICPolarity = TIM_ICPolarity_Rising;
	TIM_ICInitStructure.TIM_ICPrescaler = TIM_ICPSC_DIV1;
	TIM_ICInitStructure.TIM_ICSelection = TIM_ICSelection_DirectTI;
	TIM_ICInit(TIM2,&TIM_ICInitStructure);
	

	TIM_ICInitTypeDef TIM_ICInitStructure1;
	TIM_ICInitStructure1.TIM_Channel = TIM_Channel_2;
	TIM_ICInitStructure1.TIM_ICFilter = 0x0F;
	TIM_ICInitStructure1.TIM_ICPolarity = TIM_ICPolarity_Rising;
	TIM_ICInitStructure1.TIM_ICPrescaler = TIM_ICPSC_DIV1;
	TIM_ICInitStructure1.TIM_ICSelection = TIM_ICSelection_DirectTI;
	TIM_ICInit(TIM2,&TIM_ICInitStructure1);

	// TIM_ICInitTypeDef TIM_ICInitStructure2;
	// TIM_ICInitStructure2.TIM_Channel = TIM_Channel_3;
	// TIM_ICInitStructure2.TIM_ICFilter = 0x0F;
	// TIM_ICInitStructure2.TIM_ICPolarity = TIM_ICPolarity_Rising;
	// TIM_ICInitStructure2.TIM_ICPrescaler = TIM_ICPSC_DIV1;
	// TIM_ICInitStructure2.TIM_ICSelection = TIM_ICSelection_DirectTI;
	// TIM_ICInit(TIM2,&TIM_ICInitStructure2);
	

	// TIM_ICInitTypeDef TIM_ICInitStructure3;
	// TIM_ICInitStructure3.TIM_Channel = TIM_Channel_4;
	// TIM_ICInitStructure3.TIM_ICFilter = 0x0F;
	// TIM_ICInitStructure3.TIM_ICPolarity = TIM_ICPolarity_Rising;
	// TIM_ICInitStructure3.TIM_ICPrescaler = TIM_ICPSC_DIV1;
	// TIM_ICInitStructure3.TIM_ICSelection = TIM_ICSelection_DirectTI;
	// TIM_ICInit(TIM2,&TIM_ICInitStructure3);
	
  	TI1_Config(TIM2, TIM_ICPolarity_Rising, TIM_ICSelection_DirectTI, 0x0F);
	TI2_Config(TIM2, TIM_ICPolarity_Rising, TIM_ICSelection_DirectTI, 0x0F);
	// TI3_Config(TIM2, TIM_ICPolarity_Rising, TIM_ICSelection_DirectTI, 0x0F);
	// TI4_Config(TIM2, TIM_ICPolarity_Rising, TIM_ICSelection_DirectTI, 0x0F);

	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

	NVIC_InitTypeDef NVIC_InitStructure;

	NVIC_InitStructure.NVIC_IRQChannel = TIM2_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
	NVIC_Init(&NVIC_InitStructure);

	TIM_ITConfig(TIM2, TIM_IT_CC1, ENABLE);
	TIM_ITConfig(TIM2, TIM_IT_CC2, ENABLE);
	// TIM_ITConfig(TIM2, TIM_IT_CC3, ENABLE);
	// TIM_ITConfig(TIM2, TIM_IT_CC4, ENABLE);

//	TIM_SelectInputTrigger(TIM2,TIM_TS_TI1FP1); 
//	TIM_SelectSlaveMode(TIM2,TIM_SlaveMode_Reset);
  
	TIM_Cmd(TIM2,ENABLE);

}

void ICTIM4_Init(void){
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB,ENABLE);
  
	GPIO_PinAFConfig(GPIOB,GPIO_PinSource6,GPIO_AF_TIM4);	
	GPIO_PinAFConfig(GPIOB,GPIO_PinSource8,GPIO_AF_TIM4);	


	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_8;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
  
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
	TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseInitStructure.TIM_Period = 20000-1;//arr
	TIM_TimeBaseInitStructure.TIM_Prescaler = 84-1;//psc
	TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 0;
	TIM_TimeBaseInit(TIM4,&TIM_TimeBaseInitStructure);

 
	TIM_ICInitTypeDef TIM_ICInitStructure;
	TIM_ICInitStructure.TIM_Channel = TIM_Channel_1;
	TIM_ICInitStructure.TIM_ICFilter = 0x0F;
	TIM_ICInitStructure.TIM_ICPolarity = TIM_ICPolarity_Rising;
	TIM_ICInitStructure.TIM_ICPrescaler = TIM_ICPSC_DIV1;
	TIM_ICInitStructure.TIM_ICSelection = TIM_ICSelection_DirectTI;
	TIM_ICInit(TIM4,&TIM_ICInitStructure);

	TIM_ICInitTypeDef TIM_ICInitStructure1;
	TIM_ICInitStructure1.TIM_Channel = TIM_Channel_3;
	TIM_ICInitStructure1.TIM_ICFilter = 0x0F;
	TIM_ICInitStructure1.TIM_ICPolarity = TIM_ICPolarity_Rising;
	TIM_ICInitStructure1.TIM_ICPrescaler = TIM_ICPSC_DIV1;
	TIM_ICInitStructure1.TIM_ICSelection = TIM_ICSelection_DirectTI;
	TIM_ICInit(TIM4,&TIM_ICInitStructure1);

  	TI1_Config(TIM4, TIM_ICPolarity_Rising, TIM_ICSelection_DirectTI, 0x0F);
	TI3_Config(TIM4, TIM_ICPolarity_Rising, TIM_ICSelection_DirectTI, 0x0F);

	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

	NVIC_InitTypeDef NVIC_InitStructure;

	NVIC_InitStructure.NVIC_IRQChannel = TIM4_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
	NVIC_Init(&NVIC_InitStructure);

	TIM_ITConfig(TIM4, TIM_IT_CC1, ENABLE);
	TIM_ITConfig(TIM4, TIM_IT_CC3, ENABLE);
	
//	TIM_SelectInputTrigger(TIM2,TIM_TS_TI1FP1); 
//	TIM_SelectSlaveMode(TIM2,TIM_SlaveMode_Reset);
  
	TIM_Cmd(TIM4,ENABLE);

}



//OLD 其实应该也可以，只是当时原理图搞错，一直收的是通道5的信号
/*
使能了2个中断源，CCR1捕获到上升沿，CCR2捕获到下降沿会产生中断
中断服务程序需要将ccr2锁存的数据比上ccr1锁存的数据得到占空比，然后再在下一个pwm波来之前将cnt清零
进入中断时，要判断检测到的是上升沿还是下降沿
	若检测到上升沿，则得到当前ccr1的值，并计算占空比，将cnt清零
	若检测到下降沿，则得到当前ccr2的值
*/
//void TIM2_IRQHandler(void)
//{
//	OS_CPU_SR  cpu_sr = 0u;
//	
//	
//	OS_ENTER_CRITICAL();
//	OSIntEnter();
//	if(TIM_GetITStatus(TIM2, TIM_IT_CC1) == SET)
//	{
//		DataCCR1 = TIM_GetCapture1(TIM2);
//		Data = (DataCCR2+1)*100/(DataCCR1+1);
//		Duty[0] = Data*5/7;
//		TIM_SetCounter(TIM2, 0);
//		TIM_ClearITPendingBit(TIM2, TIM_IT_CC1);
//	}
//	else if(TIM_GetITStatus(TIM2, TIM_IT_CC2) == SET)
//	{
//		DataCCR2 = TIM_GetCapture2(TIM2);
//		//Serial_Printf("test");
//		TIM_ClearITPendingBit(TIM2, TIM_IT_CC2);
//	}
//	else if(TIM_GetITStatus(TIM2, TIM_IT_CC3) == SET)
//	{
//		DataCCR3 = TIM_GetCapture3(TIM2);
//		Serial_Printf("test");
//		Data1 = (DataCCR4+1)*100/(DataCCR3+1);
//		Duty[1] = Data1*5/7;
//		TIM_SetCounter(TIM2, 0);
//		TIM_ClearITPendingBit(TIM2, TIM_IT_CC3);		
//	}
//	else if(TIM_GetITStatus(TIM2, TIM_IT_CC4) == SET)
//	{
//		DataCCR4 = TIM_GetCapture4(TIM2);
//		TIM_ClearITPendingBit(TIM2, TIM_IT_CC4);
//	}
//	OSIntExit();
//	OS_EXIT_CRITICAL();
//}

//NEW



//问题出现在接收机这里，偶尔会爆异常高的值，已经解决，更新了接收pwm的策略，并加了互斥锁
void TIM2_IRQHandler(void)
{
	OS_CPU_SR  cpu_sr = 0u;
	
	uint8_t i;
	uint16_t pulse_width;
	OS_ENTER_CRITICAL();
	OSIntEnter();
	if(TIM_GetITStatus(TIM2, TIM_IT_CC1) == SET)
	{
		i = 0;
		if (TIM2_CAPTURE_STA[i]) { //已捕获到低电平，说明此时捕获到下降沿
			TIM2_CAPTURE_STA[i] = 0; //更改捕获状态
			TIM2_CAPTURE_VAL[i][1] = TIM_GetCapture1(TIM2); //读取下降沿对应计数器值
			
			if(TIM2_CAPTURE_VAL[i][1] > TIM2_CAPTURE_VAL[i][0]){
				pulse_width = TIM2_CAPTURE_VAL[i][1] - TIM2_CAPTURE_VAL[i][0];
			}else {
                // 处理计数器溢出情况
                pulse_width = (TIM2->ARR - TIM2_CAPTURE_VAL[i][0]) + TIM2_CAPTURE_VAL[i][1];
            }

			// 验证脉宽是否合理（标准PWM信号一般在1000-2000μs）
            if(pulse_width >= 800 && pulse_width <= 2200) {
                pwm_IN[2] = pulse_width;
				last_pwm_update_time[2] = OSTimeGet();  // 更新时间戳
				pwm_signal_valid[2] = 1;               // 标记信号有效
            }

			TIM2->CCER &= ~(0x0001 << (1 + 4 * i)); //CCxP=00 通道上升沿捕获
		} else { //捕获到上升沿
			TIM2_CAPTURE_STA[i] = 1; //更改捕获状态
			TIM2_CAPTURE_VAL[i][0] = TIM_GetCapture1(TIM2); //读取上升沿对应计数器值
			//pwm_IN[2] = TIM2_CAPTURE_VAL[i][1]*1000 / TIM2_CAPTURE_VAL[i][0] ; //计算占空比				
			//TIM_SetCounter(TIM2, 0);
			TIM2->CCER |= (0x0001 << (1 + 4 * i)); //CCxP=01 通道下降沿捕获
		}
        TIM_ClearITPendingBit(TIM2, TIM_IT_CC1);
    
	}
	if(TIM_GetITStatus(TIM2, TIM_IT_CC2) == SET)
	{
		i = 1;
		if (TIM2_CAPTURE_STA[i]) { //已捕获到低电平，说明此时捕获到下降沿
			TIM2_CAPTURE_STA[i] = 0; //更改捕获状态
			TIM2_CAPTURE_VAL[i][1] = TIM_GetCapture2(TIM2); //读取下降沿对应计数器值
			if(TIM2_CAPTURE_VAL[i][1] > TIM2_CAPTURE_VAL[i][0]){
				pulse_width = TIM2_CAPTURE_VAL[i][1] - TIM2_CAPTURE_VAL[i][0];
			}else {
                // 处理计数器溢出情况
                pulse_width = (TIM2->ARR - TIM2_CAPTURE_VAL[i][0]) + TIM2_CAPTURE_VAL[i][1];
            }

			// 验证脉宽是否合理（标准PWM信号一般在1000-2000μs）
            if(pulse_width >= 800 && pulse_width <= 2200) {
                pwm_IN[0] = pulse_width;
				last_pwm_update_time[0] = OSTimeGet();  // 更新时间戳
				pwm_signal_valid[0] = 1;               // 标记信号有效
            }			
			
			TIM2->CCER &= ~(0x0001 << (1 + 4 * 1)); //CCxP=00 通道上升沿捕获
		} else { //捕获到上升沿
			TIM2_CAPTURE_STA[i] = 1; //更改捕获状态
			TIM2_CAPTURE_VAL[i][0] = TIM_GetCapture2(TIM2); //读取上升沿对应计数器值
			//pwm_IN[0] = TIM2_CAPTURE_VAL[i][1]*1000 / TIM2_CAPTURE_VAL[i][0] ; //计算占空比
			//占空比大于1的原因可能是第二次捕获上升沿的时候发生了溢出就是arr以及满了
			//期望的是一次上升下降都在我的一个计数周期内，但实际上，我的周期可能太短了
			//TIM_SetCounter(TIM2, 0);
			TIM2->CCER |= (0x0001 << (1 + 4 * 1)); //CCxP=01 通道下降沿捕获
		}
		TIM_ClearITPendingBit(TIM2, TIM_IT_CC2);
	}

	//遥控器通道没问题，pa3口子不太行，TIM是没问题的，给油门信号扔给他也触发不了中断，另外ch6信号是2000-1000（下）
	// if(TIM_GetITStatus(TIM2, TIM_IT_CC4) == SET)
	// {
	// 	i = 3;
	// 	if (TIM2_CAPTURE_STA[i]) { //已捕获到低电平，说明此时捕获到下降沿
	// 		TIM2_CAPTURE_STA[i] = 0; //更改捕获状态
	// 		TIM2_CAPTURE_VAL[i][1] = TIM_GetCapture3(TIM2); //读取下降沿对应计数器值
			
	// 		if(TIM2_CAPTURE_VAL[i][1] > TIM2_CAPTURE_VAL[i][0]){
	// 			pulse_width = TIM2_CAPTURE_VAL[i][1] - TIM2_CAPTURE_VAL[i][0];
	// 		}else {
    //             // 处理计数器溢出情况
    //             pulse_width = (TIM2->ARR - TIM2_CAPTURE_VAL[i][0]) + TIM2_CAPTURE_VAL[i][1];
    //         }

	// 		// 验证脉宽是否合理（标准PWM信号一般在1000-2000μs）
    //         if(pulse_width >= 800 && pulse_width <= 2200) {
    //             Receicer_lock = pulse_width;
    //         }

	// 		TIM2->CCER &= ~(0x0001 << (1 + 4 * i)); //CCxP=00 通道上升沿捕获
	// 	} else { //捕获到上升沿
	// 		TIM2_CAPTURE_STA[i] = 1; //更改捕获状态
	// 		TIM2_CAPTURE_VAL[i][0] = TIM_GetCapture3(TIM2); //读取上升沿对应计数器值
	// 		//TIM_SetCounter(TIM2, 0);
	// 		TIM2->CCER |= (0x0001 << (1 + 4 * i)); //CCxP=01 通道下降沿捕获
	// 	}
    //     TIM_ClearITPendingBit(TIM2, TIM_IT_CC4);
    
	// }

	OSIntExit();
	OS_EXIT_CRITICAL();
}

uint8_t TIM4_CAPTURE_STA[4];
uint16_t TIM4_CAPTURE_VAL[4][2];

void TIM4_IRQHandler(void)
{
	OS_CPU_SR  cpu_sr = 0u;
	uint16_t pulse_width;
	uint8_t i;
	OS_ENTER_CRITICAL();
	OSIntEnter();
	if(TIM_GetITStatus(TIM4, TIM_IT_CC1) == SET)
	{
		i = 0;
		if (TIM4_CAPTURE_STA[i]) { //已捕获到低电平，说明此时捕获到下降沿
			TIM4_CAPTURE_STA[i] = 0; //更改捕获状态
			TIM4_CAPTURE_VAL[i][1] = TIM_GetCapture1(TIM4); //读取下降沿对应计数器值
			
			if(TIM4_CAPTURE_VAL[i][1] > TIM4_CAPTURE_VAL[i][0]){
				pulse_width = TIM4_CAPTURE_VAL[i][1] - TIM4_CAPTURE_VAL[i][0];
			}else {
                // 处理计数器溢出情况
                pulse_width = (TIM4->ARR - TIM4_CAPTURE_VAL[i][0]) + TIM4_CAPTURE_VAL[i][1];
            }

			// 验证脉宽是否合理（标准PWM信号一般在1000-2000μs）
            if(pulse_width >= 800 && pulse_width <= 2200) {
                pwm_IN[3] = pulse_width;
				last_pwm_update_time[3] = OSTimeGet();  // 更新时间戳
				pwm_signal_valid[3] = 1;               // 标记信号有效
            }
			TIM4->CCER &= ~(0x0001 << (1 + 4 * 0)); //CCxP=00 通道上升沿捕获
		} else { //捕获到上升沿
			//TIM_SetCounter(TIM4, 0);
			TIM4_CAPTURE_STA[i] = 1; //更改捕获状态
			TIM4_CAPTURE_VAL[i][0] = TIM_GetCapture1(TIM4); //读取上升沿对应计数器值
			//pwm_IN[3] = TIM4_CAPTURE_VAL[i][1]*1000 / TIM4_CAPTURE_VAL[i][0] ; //计算占空比
			
			TIM4->CCER |= (0x0001 << (1 + 4 * 0)); //CCxP=01 通道下降沿捕获
		}
		TIM_ClearITPendingBit(TIM4, TIM_IT_CC1);
    
	}
	if(TIM_GetITStatus(TIM4, TIM_IT_CC3) == SET)
	{
		i = 2;
		if (TIM4_CAPTURE_STA[i]) { //已捕获到低电平，说明此时捕获到下降沿
			TIM4_CAPTURE_STA[i] = 0; //更改捕获状态
			TIM4_CAPTURE_VAL[i][1] = TIM_GetCapture3(TIM4); //读取下降沿对应计数器值
			
			if(TIM4_CAPTURE_VAL[i][1] > TIM4_CAPTURE_VAL[i][0]){
				pulse_width = TIM4_CAPTURE_VAL[i][1] - TIM4_CAPTURE_VAL[i][0];
			}else {
                // 处理计数器溢出情况
                pulse_width = (TIM4->ARR - TIM4_CAPTURE_VAL[i][0]) + TIM4_CAPTURE_VAL[i][1];
            }

			// 验证脉宽是否合理（标准PWM信号一般在1000-2000μs）
            if(pulse_width >= 800 && pulse_width <= 2200) {
                pwm_IN[1] = pulse_width;
				last_pwm_update_time[1] = OSTimeGet();  // 更新时间戳
				pwm_signal_valid[1] = 1;               // 标记信号有效
            }

			TIM4->CCER &= ~(0x0001 << (1 + 4 * 2)); //CCxP=00 通道上升沿捕获
		} else { //捕获到上升沿
			TIM4_CAPTURE_STA[i] = 1; //更改捕获状态
			TIM4_CAPTURE_VAL[i][0] = TIM_GetCapture3(TIM4); //读取上升沿对应计数器值
							//pwm_IN[1] = TIM4_CAPTURE_VAL[i][1]*1000 / TIM4_CAPTURE_VAL[i][0] ; //计算占空比
							//IM_SetCounter(TIM4, 0);
			TIM4->CCER |= (0x0001 << (1 + 4 * 2)); //CCxP=01 通道下降沿捕获
		}
		TIM_ClearITPendingBit(TIM4, TIM_IT_CC3);
	}
	OSIntExit();
	OS_EXIT_CRITICAL();
}



























/*现在的问题：捕获不到PWM信号（电平跳变信号），CCR始终为0*/
