#ifndef __KEY_HW_RECOMMANDCOFIG_H
#define __KEY_HW_RECOMMANDCOFIG_H
#include "stm32f4xx.h"
#include "User_Pin_Map.h"
/*按所需配置的推荐硬件参数直接赋值结构体*/
static inline void Key_RecommandGPIOConfig(GPIO_InitTypeDef* GPIO_Init_Struct){
	GPIO_Init_Struct->GPIO_Mode = GPIO_Mode_IN;
	GPIO_Init_Struct->GPIO_OType = 0;
	GPIO_Init_Struct->GPIO_PuPd = GPIO_PuPd_UP;										//默认上拉，可外部覆盖
	GPIO_Init_Struct->GPIO_Speed = GPIO_Speed_50MHz;
}

static inline void Key_RecommandEXTIConfig(EXTI_InitTypeDef* EXTI_Init_Struct){
	EXTI_Init_Struct->EXTI_LineCmd = ENABLE;										
	EXTI_Init_Struct->EXTI_Mode = EXTI_Mode_Interrupt;
	EXTI_Init_Struct->EXTI_Trigger = (EXTITrigger_TypeDef)EDGE_FALL;
}

#endif