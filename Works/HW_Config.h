#ifndef __HW_CONFIG_H
#define __HW_CONFIG_H

#include "stm32f4xx.h"

//电机1
#define MOTOR1_IN1
#define MOTOR1_IN2
#define MOTOR1_PWMA
#define MOTOR1_TIMx
#define MOTOR1_TIMx_CHx
#define MOTOR1_TIMx_ARR
#define MOTOR1_TIMx_PSC

//电机2
#define MOTOR2_IN1
#define MOTOR2_IN2
#define MOTOR2_PWMB
#define MOTOR2_TIMx
#define MOTOR2_TIMx_CHx
#define MOTOR2_TIMx_ARR
#define MOTOR2_TIMx_PSC

//编码器1
#define ENCODER1_TIMx
#define ENCODER1_PINA
#define ENCODER1_PINB
#define ENCODER1_TIMx_CH1
#define ENCODER1_TIMx_CH2

//编码器2
#define ENCODER2_TIMx
#define ENCODER2_PINA
#define ENCODER2_PINB
#define ENCODER2_TIMx_CH1
#define ENCODER2_TIMx_CH2

//I2C（OLED、MPU6050）
#define I2Cx
#define I2Cx_SCL
#define I2Cx_SDA
#define I2Cx_CLOCK_SPEED
#define I2Cx_MODE
#define I2Cx_DUTYCYCLE
#define I2Cx_OWNADDRESSL
#define I2Cx_ACK
#define I2Cx_ACKNOWLEDGEADDRESS
#define I2Cx_OLED_ADDRESS
#define I2Cx_MPU6050_ADDRESS

//USART（蓝牙串口透传）
#define UARTx
#define UARTx_RX
#define UARTx_TX
#define UARTx_BAUDRATE
#define UARTx_WORDLENTH
#define UARTx_STOPBITS
#define UARTx_PARITY
#define UARTx_MODE
#define UARTx_HARDWAREFLOWCONTROL


void HW_Init(void);



#endif
