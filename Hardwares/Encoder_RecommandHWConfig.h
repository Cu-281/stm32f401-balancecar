#ifndef __NCODER_RECOMMANDCONFIG
#define __NCODER_RECOMMANDCONFIG
#include "stm32f4xx.h"

static inline void Encoder_RecommandGPIOConfig(GPIO_InitTypeDef* GPIO_Init_Struct){
	GPIO_Init_Struct->GPIO_Mode = GPIO_Mode_AF;
	GPIO_Init_Struct->GPIO_OType = GPIO_OType_PP;
	GPIO_Init_Struct->GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_Init_Struct->GPIO_Speed = GPIO_Speed_50MHz;
}

static inline void Encoder_RecommandTimeBaseConfig(TIM_TimeBaseInitTypeDef* TIM_TimeBaseInitStruct){
	TIM_TimeBaseInitStruct->TIM_ClockDivision = TIM_CKD_DIV1;
//	TIM_TimeBaseInitStruct->TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseInitStruct->TIM_Period = 0xFFFFFFFF;			//16位（除了TIM2和TIM5）定时器会被截断为0xFFFF，介意可以在外面覆盖
	TIM_TimeBaseInitStruct->TIM_Prescaler = 0;
}

static inline void Encoder_RecommandICConfig(TIM_ICInitTypeDef* TIM_ICInitStruct){
	TIM_ICInitStruct->TIM_ICFilter = 0x08;
	TIM_ICInitStruct->TIM_ICPrescaler = TIM_ICPSC_DIV1;
//	TIM_ICInitStruct->TIM_ICPolarity = TIM_ICPolarity_BothEdge;
//	TIM_ICInitStruct->TIM_ICSelection = TIM_ICSelection_IndirectTI;
}




#endif
