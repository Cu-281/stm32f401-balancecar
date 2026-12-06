#ifndef __HW_CONFIG_H
#define __HW_CONFIG_H

#include "stm32f4xx.h"
#include "SH_gpio.h"
#include "SH_clock.h"
#include "SH_tim.h"
#include "I2C_Driver.h"
#include "key.h"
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

/* ---------- I2C（OLED、MPU6050） ---------- */
#define I2Cx                  					I2C1
#define I2Cx_SCL              					GPIO_Pin_6        /* PB6  */
#define I2Cx_SDA              					GPIO_Pin_7        /* PB6  */
#define I2Cx_GPIO             					GPIOB
#define I2Cx_GPIO_PUPD		 					GPIO_PuPd_UP
#define I2Cx_AF               					GPIO_AF_I2C1
#define I2Cx_PIN_SOURCE_SCL   					GPIO_PinSource6
#define I2Cx_PIN_SOURCE_SDA   					GPIO_PinSource7
#define I2Cx_CLOCK_SPEED      					400000            /* 400kHz 快速模式 */
#define I2Cx_MODE             					I2C_Mode_I2C
#define I2Cx_DUTYCYCLE        					I2C_DutyCycle_2
#define I2Cx_OWNADDRESSL      					0x00
#define I2Cx_ACK              					I2C_Ack_Enable
#define I2Cx_ACKNOWLEDGEADDRESS 				I2C_AcknowledgedAddress_7bit
#define I2Cx_OLED_ADDRESS     					0x3C              /* SSD1306 默认 0x3C<<1 */
#define I2Cx_QMI8658_ADDRESS  					0x6B              /* QMI8658 */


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

//按键引脚
#define KEY1_PORT								GPIOC
#define KEY1_PIN								GPIO_Pin_15
#define KEY1_LINE								EXTI_Line15
#define KEY2_PORT								GPIOB
#define KEY2_PIN								GPIO_Pin_8
#define KEY2_LINE								EXTI_Line8
#define KEY3_PORT								GPIOA
#define KEY3_PIN								GPIO_Pin_6
#define KEY3_LINE								EXTI_Line6
#define KEY4_PORT								GPIOB
#define KEY4_PIN								GPIO_Pin_2
#define KEY4_LINE								EXTI_Line2

void HW_Init(void);



#endif
