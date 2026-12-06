#ifndef __MOTOR_HW_RECOMMANDCOFIG_H
#define __MOTOR_HW_RECOMMANDCOFIG_H
#include "stm32f4xx.h"
/*库推荐结构体参数配置，注意自己调用Init，时钟和复用，调用完也要自己指定配置对象参数*/
static inline void Motor_RecommandINIOConfig(GPIO_InitTypeDef* GPIO_Init_Struct){
	GPIO_Init_Struct->GPIO_Mode = GPIO_Mode_OUT;
	GPIO_Init_Struct->GPIO_OType = GPIO_OType_PP;
	GPIO_Init_Struct->GPIO_PuPd = 0;
	GPIO_Init_Struct->GPIO_Speed = GPIO_Speed_50MHz;
}

static inline void Motor_RecommandPWMIOConfig(GPIO_InitTypeDef* GPIO_Init_Struct){
	GPIO_Init_Struct->GPIO_Mode = GPIO_Mode_AF;
	GPIO_Init_Struct->GPIO_OType = GPIO_OType_PP;
	GPIO_Init_Struct->GPIO_PuPd = 0;
	GPIO_Init_Struct->GPIO_Speed = GPIO_Speed_50MHz;
}

static inline void Motor_RecommandTimeBaseConfig(TIM_TimeBaseInitTypeDef* TIM_TimeBaseInitStruct){
	TIM_TimeBaseInitStruct->TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseInitStruct->TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseInitStruct->TIM_Period = 83;
	TIM_TimeBaseInitStruct->TIM_Prescaler = 999;
}

static inline void Motor_RecommandOCConfig(TIM_OCInitTypeDef* TIM_OCInitStruct){
	TIM_OCInitStruct->TIM_OCMode = TIM_OCMode_PWM1;           // PWM模式1（向上计数时，CCR<CNT时输出有效）
    TIM_OCInitStruct->TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStruct->TIM_OutputNState = TIM_OutputNState_Disable; // 互补通道不用
    TIM_OCInitStruct->TIM_Pulse = 0;                          // 初始占空比 = 0
    TIM_OCInitStruct->TIM_OCPolarity = TIM_OCPolarity_High;   // 有效电平为高
    TIM_OCInitStruct->TIM_OCNPolarity = TIM_OCNPolarity_High; // 无用
    TIM_OCInitStruct->TIM_OCIdleState = TIM_OCIdleState_Reset;
    TIM_OCInitStruct->TIM_OCNIdleState = TIM_OCNIdleState_Reset;
}



#endif