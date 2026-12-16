#ifndef __motor_h
#define __motor_h
#include "stm32f4xx.h"                  // Device header
#include <stdlib.h>
#include "motor_RecommandHWConfig.h"

#ifndef MAX_MOTOR_NUM
#define MAX_MOTOR_NUM 2
#endif

#if MAX_MOTOR_NUM > 12 || MAX_MOTOR_NUM < 0
#error "MAX_MOTOR_NUM must between 0 and 12"
#endif

typedef struct Motor_Typedef Motor_Handle;

typedef struct{
	GPIO_TypeDef* Port;
	uint16_t Pinnum;
} GPIO_Pin;

typedef struct{
	GPIO_Pin IN1;
	GPIO_Pin IN2;
	TIM_TypeDef* TIMx;
	uint8_t TIM_Chanel;
} Motor_Config_TypeDef;

Motor_Handle* Motor_Config(const Motor_Config_TypeDef* config);

void Motor_SpeedSet(Motor_Handle* motor,int speed);

void Motor_Break(Motor_Handle* motor);//急停


#endif
