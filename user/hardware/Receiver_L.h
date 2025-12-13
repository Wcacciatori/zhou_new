#ifndef __RECEIVER_L_H
#define __RECEIVER_L_H

void Receicer_Init(void);
void TIM2_IRQHandler(void);
void TIM4_IRQHandler(void);
#define PWM_SIGNAL_TIMEOUT 100  // 单位：毫秒


#endif
