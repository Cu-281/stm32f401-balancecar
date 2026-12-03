#include "HW_Config.h"

static inline void HW_Clock_Init(void){
	SH_Enable_Clock_GPIO(I2Cx_GPIO);   // 开 GPIOB 时钟
    SH_Enable_Clock_I2C(I2Cx);         // 开 I2C1 时钟
}

static inline void HW_GPIO_Init(void){
	
	GPIO_InitTypeDef GPIO;
	GPIO.GPIO_Mode = GPIO_Mode_AF;
	GPIO.GPIO_OType = GPIO_OType_OD;
	GPIO.GPIO_Pin = I2Cx_SCL;
	GPIO.GPIO_PuPd = I2Cx_GPIO_PUPD;
	GPIO.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(I2Cx_GPIO,&GPIO);
	GPIO_PinAFConfig(I2Cx_GPIO,I2Cx_PIN_SOURCE_SCL,I2Cx_AF);
	
	GPIO.GPIO_Pin = I2Cx_SDA;
	GPIO_Init(I2Cx_GPIO,&GPIO);
	GPIO_PinAFConfig(I2Cx_GPIO,I2Cx_PIN_SOURCE_SDA,I2Cx_AF);
}

I2C_DriverHandle* I2C_Driver1;
I2C_Frame RX_Frame_ARR[32];
I2C_Frame TX_Frame_ARR[32];
uint8_t RX_Byte_ARR[32];
static inline void HW_I2C_Init(void){
	
	I2C_InitTypeDef I2C;
	I2C.I2C_Ack = I2Cx_ACK;
	I2C.I2C_AcknowledgedAddress = I2Cx_ACKNOWLEDGEADDRESS;
	I2C.I2C_ClockSpeed = I2Cx_CLOCK_SPEED;
	I2C.I2C_DutyCycle = I2Cx_DUTYCYCLE;
	I2C.I2C_Mode = I2Cx_MODE;
	I2C.I2C_OwnAddress1 = I2Cx_OWNADDRESSL;
	I2C_Init(I2Cx,&I2C);
	I2C_Driver_InitFast(I2C_Driver1,I2Cx, RX_Byte_ARR, TX_Frame_ARR, RX_Frame_ARR,I2C,ISR);
	if(!I2C_AddAddr(I2C_Driver1,I2Cx_OLED_ADDRESS)){return;}
	if(!I2C_AddAddr(I2C_Driver1,I2Cx_QMI8658_ADDRESS)){return;}
}

static inline void HW_NVIC_Init(void){
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	NVIC_InitTypeDef NVIC_InitStruct;
	NVIC_InitStruct.NVIC_IRQChannel = I2C1_ER_IRQn;
	NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
	NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 1;
	NVIC_InitStruct.NVIC_IRQChannelSubPriority = 1;
	NVIC_Init(&NVIC_InitStruct);
	NVIC_EnableIRQ(I2C1_ER_IRQn);
	
	NVIC_InitStruct.NVIC_IRQChannel = I2C1_EV_IRQn;
	NVIC_Init(&NVIC_InitStruct);
	NVIC_EnableIRQ(I2C1_EV_IRQn);
}

void HW_Init(void){
	HW_Clock_Init();
	HW_GPIO_Init();
	HW_I2C_Init();
	HW_NVIC_Init();
	I2C_Cmd(I2Cx,ENABLE);
}