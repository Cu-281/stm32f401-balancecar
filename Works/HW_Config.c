#include "PageManage.h"

static inline void HW_Clock_Init(void){
	SH_Enable_Clock_GPIO(I2Cx_GPIO);   // 开 GPIOB 时钟
    SH_Enable_Clock_I2C(I2Cx);         // 开 I2C1 时钟
	SH_Enable_Clock_GPIO(KEY1_PORT);   // KEY1端口时钟
	SH_Enable_Clock_GPIO(KEY2_PORT);   // KEY2端口时钟
	SH_Enable_Clock_GPIO(MOTOR1_IN1PORT);
	SH_Enable_Clock_GPIO(MOTOR1_IN2PORT);
	SH_Enable_Clock_GPIO(MOTOR1_PWMAPORT);
	SH_Enable_Clock_GPIO(MOTOR2_IN1PORT);
	SH_Enable_Clock_GPIO(MOTOR2_IN2PORT);
	SH_Enable_Clock_GPIO(MOTOR2_PWMBPORT);
	SH_Enable_Clock_TIM(MOTOR2_TIMx);
	SH_Enable_Clock_TIM(ENCODER1_TIMx);
	SH_Enable_Clock_TIM(ENCODER2_TIMx);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);//EXTI时钟
}

static inline void HW_GPIO_Init(void){
//	I2C引脚初始化
	GPIO_InitTypeDef GPIO;
	GPIO.GPIO_Pin = I2Cx_SCL;
	I2C_RecommandGPIOConfig(&GPIO);
	GPIO_Init(I2Cx_GPIO,&GPIO);
	GPIO_PinAFConfig(I2Cx_GPIO,I2Cx_PIN_SOURCE_SCL,I2Cx_AF);
	
	GPIO.GPIO_Pin = I2Cx_SDA;
	GPIO_Init(I2Cx_GPIO,&GPIO);
	GPIO_PinAFConfig(I2Cx_GPIO,I2Cx_PIN_SOURCE_SDA,I2Cx_AF);
//	按键引脚初始化
	GPIO.GPIO_Pin = KEY1_PIN;
	Key_RecommandGPIOConfig(&GPIO);
	GPIO_Init(KEY1_PORT,&GPIO);
	
	GPIO.GPIO_Pin = KEY2_PIN;
	Key_RecommandGPIOConfig(&GPIO);
	GPIO_Init(KEY2_PORT,&GPIO);	
//	电机引脚
	GPIO.GPIO_Pin = MOTOR1_IN1;
	Motor_RecommandINIOConfig(&GPIO);
	GPIO_Init(MOTOR1_IN1PORT,&GPIO);
	
	GPIO.GPIO_Pin = MOTOR1_IN2;
	Motor_RecommandINIOConfig(&GPIO);
	GPIO_Init(MOTOR1_IN2PORT,&GPIO);
	
	GPIO.GPIO_Pin = MOTOR1_PWMA;
	Motor_RecommandPWMIOConfig(&GPIO);
	GPIO_Init(MOTOR2_PWMBPORT,&GPIO);
	GPIO_PinAFConfig(MOTOR1_PWMAPORT, MOTOR1_PWMAPINSOURCE, MOTOR1_PWMA_AF);
	
	GPIO.GPIO_Pin = MOTOR2_IN1;
	Motor_RecommandINIOConfig(&GPIO);
	GPIO_Init(MOTOR2_IN1PORT,&GPIO);
	
	GPIO.GPIO_Pin = MOTOR2_IN2;
	Motor_RecommandINIOConfig(&GPIO);
	GPIO_Init(MOTOR2_IN2PORT,&GPIO);
	
	GPIO.GPIO_Pin = MOTOR2_PWMB;
	Motor_RecommandPWMIOConfig(&GPIO);
	GPIO_Init(MOTOR2_PWMBPORT,&GPIO);
	GPIO_PinAFConfig(MOTOR2_PWMBPORT, MOTOR2_PWMBPINSOURCE, MOTOR2_PWMB_AF);
	
//	编码器引脚
	GPIO.GPIO_Pin = ENCODER1_PINA;
	Encoder_RecommandGPIOConfig(&GPIO);
	GPIO_Init(ENCODER1_PINAPORT,&GPIO);
	
	GPIO.GPIO_Pin = ENCODER1_PINB;
	Encoder_RecommandGPIOConfig(&GPIO);
	GPIO_Init(ENCODER1_PINBPORT,&GPIO);
	GPIO_PinAFConfig(ENCODER1_PINAPORT, ENCODER1_PINASOURCE, ENCODER1_AF);
	GPIO_PinAFConfig(ENCODER1_PINBPORT, ENCODER1_PINBSOURCE, ENCODER1_AF);
	
	GPIO.GPIO_Pin = ENCODER2_PINA;
	Encoder_RecommandGPIOConfig(&GPIO);
	GPIO_Init(ENCODER2_PINAPORT,&GPIO);
	
	GPIO.GPIO_Pin = ENCODER2_PINB;
	Encoder_RecommandGPIOConfig(&GPIO);
	GPIO_Init(ENCODER2_PINBPORT,&GPIO);
	GPIO_PinAFConfig(ENCODER2_PINAPORT, ENCODER2_PINASOURCE, ENCODER2_AF);
	GPIO_PinAFConfig(ENCODER2_PINBPORT, ENCODER2_PINBSOURCE, ENCODER2_AF);
}

static inline void HW_TimeBase_Init(void){
//	电机时基
	TIM_TimeBaseInitTypeDef TimeBase;
	Motor_RecommandTimeBaseConfig(&TimeBase);
	TIM_TimeBaseInit(MOTOR1_TIMx,&TimeBase);
	
	Motor_RecommandTimeBaseConfig(&TimeBase);
	TIM_TimeBaseInit(MOTOR2_TIMx,&TimeBase);
	
	Encoder_RecommandTimeBaseConfig(&TimeBase);
	TIM_TimeBaseInit(ENCODER1_TIMx,&TimeBase);
	
	Encoder_RecommandTimeBaseConfig(&TimeBase);
	TIM_TimeBaseInit(ENCODER2_TIMx,&TimeBase);
}

static inline void HW_TIM_OC_Init(void){
//	电机OC
	TIM_OCInitTypeDef OC;
	Motor_RecommandOCConfig(&OC);
	TIM_OC1Init(MOTOR1_TIMx,&OC);
	
	Motor_RecommandOCConfig(&OC);
	TIM_OC2Init(MOTOR2_TIMx,&OC);
}

static inline void HW_TIM_IC_Init(void){
//	编码器IC
	TIM_ICInitTypeDef IC;
	Encoder_RecommandICConfig(&IC);
	TIM_ICInit(ENCODER1_TIMx,&IC);
	TIM_EncoderInterfaceConfig(ENCODER1_TIMx, ENCODER1_MODE,
                                ENCODER1_CH1_POLARITY, ENCODER1_CH2_POLARITY);
	
	Encoder_RecommandICConfig(&IC);
	TIM_ICInit(ENCODER2_TIMx,&IC);
	TIM_EncoderInterfaceConfig(ENCODER2_TIMx, ENCODER2_MODE,
                                ENCODER2_CH1_POLARITY, ENCODER2_CH2_POLARITY);
}

static inline void HW_EXTI_Init(void){
//	EXTI初始化
	EXTI_InitTypeDef EXTI_Initer;
	EXTI_Initer.EXTI_Line = KEY1_LINE;
	Key_RecommandEXTIConfig(&EXTI_Initer);
	EXTI_Init(&EXTI_Initer);
	SYSCFG_EXTILineConfig(KEY1_PORT_SOURCE, KEY1_PIN_SOURCE);
	
	EXTI_Initer.EXTI_Line = KEY2_LINE;
	Key_RecommandEXTIConfig(&EXTI_Initer);
	EXTI_Init(&EXTI_Initer);
	SYSCFG_EXTILineConfig(KEY2_PORT_SOURCE, KEY2_PIN_SOURCE);
}

I2C_DriverHandle* I2C_Driver1;
I2C_Frame RX_Frame_ARR[32];
I2C_Frame TX_Frame_ARR[32];
uint8_t RX_Byte_ARR[32];
static inline void HW_I2C_Init(void){
	
	I2C_InitTypeDef I2C;
	I2C_RecommandI2CConfig(&I2C);
	I2C.I2C_OwnAddress1 = I2Cx_OWNADDRESSL;
	I2C_Init(I2Cx,&I2C);
	I2C_Driver_InitFast(I2C_Driver1,I2Cx, RX_Byte_ARR, TX_Frame_ARR, RX_Frame_ARR,I2C,ISR);
	if(!I2C_AddAddr(I2C_Driver1,I2Cx_OLED_ADDRESS)){return;}
	if(!I2C_AddAddr(I2C_Driver1,I2Cx_QMI8658_ADDRESS)){return;}
}

static inline void HW_NVIC_Init(void){
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);
	NVIC_InitTypeDef NVIC_InitStruct;
	NVIC_InitStruct.NVIC_IRQChannel = I2C1_ER_IRQn;
	NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
	NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 5;
	NVIC_InitStruct.NVIC_IRQChannelSubPriority = 0;
	NVIC_Init(&NVIC_InitStruct);
	NVIC_EnableIRQ(I2C1_ER_IRQn);
	
	NVIC_InitStruct.NVIC_IRQChannel = I2C1_EV_IRQn;
	NVIC_Init(&NVIC_InitStruct);
	NVIC_EnableIRQ(I2C1_EV_IRQn);
	
	NVIC_InitStruct.NVIC_IRQChannel = EXTI15_10_IRQn;
	NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
	NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 6;
	NVIC_InitStruct.NVIC_IRQChannelSubPriority = 0;
	NVIC_Init(&NVIC_InitStruct);
	NVIC_EnableIRQ(EXTI15_10_IRQn);
	
	NVIC_InitStruct.NVIC_IRQChannel = EXTI9_5_IRQn;
	NVIC_Init(&NVIC_InitStruct);
	NVIC_EnableIRQ(EXTI9_5_IRQn);
}

void HW_Init(void){
	HW_Clock_Init();
	HW_GPIO_Init();
	HW_TimeBase_Init();
	HW_TIM_IC_Init();
	HW_TIM_OC_Init();
	HW_I2C_Init();
	HW_EXTI_Init();
	HW_NVIC_Init();
	SH_I2C_Enable(I2Cx);
	SH_TIM_Enable(MOTOR1_TIMx);
	SH_TIM_Enable(MOTOR2_TIMx);
	SH_TIM_Enable(ENCODER1_TIMx);
	SH_TIM_Enable(ENCODER2_TIMx);
	SH_TIM_PWMEnable(MOTOR1_TIMx);
	SH_TIM_PWMEnable(MOTOR2_TIMx);
//	SH_GPIO_SetPins(MOTOR1_IN1PORT,MOTOR1_IN1);
//	SH_GPIO_ResetPins(MOTOR1_IN2PORT,MOTOR1_IN2);
//	SH_GPIO_SetPins(MOTOR2_IN1PORT,MOTOR2_IN1);
//	SH_GPIO_ResetPins(MOTOR2_IN2PORT,MOTOR2_IN2);
//	TIM1->CCR1 = 500;
//	TIM1->CCR2 = 500;
}