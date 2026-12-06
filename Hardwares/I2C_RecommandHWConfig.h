#ifndef __I2C_HW_RECOMMANDCOFIG_H
#define __I2C_HW_RECOMMANDCOFIG_H
#include "stm32f4xx.h"
/*按所需配置的推荐硬件参数直接赋值结构体*/
static inline void I2C_RecommandGPIOConfig(GPIO_InitTypeDef* GPIO_Init_Struct){
	GPIO_Init_Struct->GPIO_Mode = GPIO_Mode_AF;
	GPIO_Init_Struct->GPIO_OType = GPIO_OType_OD;
	GPIO_Init_Struct->GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_Init_Struct->GPIO_Speed = GPIO_Speed_50MHz;
}

static inline void I2C_RecommandI2CConfig(I2C_InitTypeDef* I2C_Init_Struct){
	I2C_Init_Struct->I2C_Ack = I2C_Ack_Enable;
	I2C_Init_Struct->I2C_ClockSpeed = 400000;								//默认快速模式
	I2C_Init_Struct->I2C_DutyCycle = I2C_DutyCycle_16_9;
	I2C_Init_Struct->I2C_Mode = I2C_Mode_I2C;
	I2C_Init_Struct->I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;
}

#endif