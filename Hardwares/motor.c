#include "stm32f4xx.h"                  // Device header
#include "motor.h"

struct Motor_Typedef{
	uint32_t BSRR_PinStatus_Stop[3];
	uint32_t BSRR_PinStatus_Forword[3];
	uint32_t BSRR_PinStatus_Backword[3];
	uint32_t BSRR_PinStatus_Break[3];
	__IO uint32_t* ccr;
	int nowspeed;
};

static struct Motor_Typedef Motors[MAX_MOTOR_NUM] = {0};
static uint8_t motor_num = 0;

static inline uint8_t Port_to_idx(GPIO_TypeDef* GPIOx)
{
	if(GPIOx == GPIOA){return 0;}
	else if(GPIOx == GPIOB){return 1;}
	else if(GPIOx == GPIOC){return 2;}
	return 0;
}

static inline void Pin_To_BSRR(GPIO_Pin Pin,uint32_t* BSRRmask,uint8_t statu)
{
	uint8_t a = statu ? 16 : 0;
	BSRRmask[Port_to_idx(Pin.Port)] |= Pin.Pinnum << a;
}

static inline __IO uint32_t* TIMChanel_To_CCR(TIM_TypeDef* TIMx,uint8_t Chanel)
{
	switch(Chanel){
		case 1:
			return &TIMx->CCR1;
			break;
		case 2:
			return &TIMx->CCR2;
			break;
		case 3:
			return &TIMx->CCR3;
			break;
		case 4:
			return &TIMx->CCR4;
			break;
		default:
			break;
	}
}

static inline void Set_BSRR(uint32_t* BSRR)
{
	GPIOA->BSRR = BSRR[0];
	GPIOB->BSRR = BSRR[1];
	GPIOC->BSRR = BSRR[2];
}

Motor_Handle Motor_Config(const Motor_Config_TypeDef* config)
{
	if(config == NULL || motor_num >= MAX_MOTOR_NUM){return NULL;}
	Pin_To_BSRR(config->IN1,Motors[motor_num].BSRR_PinStatus_Stop,0);
	Pin_To_BSRR(config->IN2,Motors[motor_num].BSRR_PinStatus_Stop,0);
	Pin_To_BSRR(config->IN1,Motors[motor_num].BSRR_PinStatus_Forword,1);
	Pin_To_BSRR(config->IN2,Motors[motor_num].BSRR_PinStatus_Forword,0);
	Pin_To_BSRR(config->IN1,Motors[motor_num].BSRR_PinStatus_Backword,0);
	Pin_To_BSRR(config->IN2,Motors[motor_num].BSRR_PinStatus_Backword,1);
	Pin_To_BSRR(config->IN1,Motors[motor_num].BSRR_PinStatus_Break,1);
	Pin_To_BSRR(config->IN2,Motors[motor_num].BSRR_PinStatus_Break,1);
	Motors[motor_num].ccr = TIMChanel_To_CCR(config->TIMx,config->TIM_Chanel);
	Motors[motor_num].nowspeed = 0;
	return &Motors[motor_num++];
}

void Motor_SpeedSet(Motor_Handle motor,int speed)
{
	if(speed == 0){Set_BSRR(motor->BSRR_PinStatus_Stop);}
	else if(speed < 0){
		uint32_t abs = -speed;
		if(motor->nowspeed > 0){
			Set_BSRR(motor->BSRR_PinStatus_Stop);
			*motor->ccr = abs;
			Set_BSRR(motor->BSRR_PinStatus_Backword);
		}else{
			*motor->ccr = abs;
			Set_BSRR(motor->BSRR_PinStatus_Backword);
		}
	}else if(speed > 0){
		uint32_t abs = speed;
		if(motor->nowspeed < 0){
			Set_BSRR(motor->BSRR_PinStatus_Stop);
			*motor->ccr = abs;
			Set_BSRR(motor->BSRR_PinStatus_Forword);
		}else{
			*motor->ccr = abs;
			Set_BSRR(motor->BSRR_PinStatus_Forword);
		}
	}
	motor->nowspeed = speed;
}

void Motor_Break(Motor_Handle motor)//急停
{
	Set_BSRR(motor->BSRR_PinStatus_Break);
}


