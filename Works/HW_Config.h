#ifndef __HW_CONFIG_H
#define __HW_CONFIG_H

#include "stm32f4xx.h"
#include "SH_gpio.h"
#include "SH_clock.h"
#include "SH_tim.h"
#include "I2C_Driver.h"
#include "key.h"
#include "motor.h"
#include "Encoder_RecommandHWConfig.h"

/* ======================== 电机1 (TIM1_CH1, PA8) ======================== */
#define MOTOR1_IN1                  GPIO_Pin_10
#define MOTOR1_IN1PORT              GPIOA
#define MOTOR1_IN2                  GPIO_Pin_11
#define MOTOR1_IN2PORT              GPIOA
#define MOTOR1_PWMA                 GPIO_Pin_8
#define MOTOR1_PWMAPORT             GPIOA
#define MOTOR1_PWMAPINSOURCE        GPIO_PinSource8
#define MOTOR1_PWMA_AF              GPIO_AF_TIM1      /* AF1 */
#define MOTOR1_TIMx                 TIM1
#define MOTOR1_TIMx_CHx             TIM_Channel_1     /* [修正] 原 TIM_CHANNEL_1 为 HAL 写法 */
#define MOTOR1_TIMx_ARR             999
#define MOTOR1_TIMx_PSC             83                /* 168MHz/(83+1)=2MHz, PWM=2kHz */

/* ======================== 电机2 (TIM1_CH2, PA9) ======================== */
#define MOTOR2_IN1                  GPIO_Pin_4
#define MOTOR2_IN1PORT              GPIOB
#define MOTOR2_IN2                  GPIO_Pin_5
#define MOTOR2_IN2PORT              GPIOB
#define MOTOR2_PWMB                 GPIO_Pin_9
#define MOTOR2_PWMBPORT             GPIOA
#define MOTOR2_PWMBPINSOURCE        GPIO_PinSource9
#define MOTOR2_PWMB_AF              GPIO_AF_TIM1      /* AF1 */
#define MOTOR2_TIMx                 TIM1
#define MOTOR2_TIMx_CHx             TIM_Channel_2     /* [修正] 原 TIM_CHANNEL_2 为 HAL 写法 */
#define MOTOR2_TIMx_ARR             999
#define MOTOR2_TIMx_PSC             83

/* ======================== 编码器1 (TIM5, PA0/PA1) ======================== */
/* [修正] 原 PINB 误写为 PA0，改为 PA1 以匹配 TIM5_CH2 */
#define ENCODER1_TIMx               TIM5
#define ENCODER1_PINA               GPIO_Pin_0
#define ENCODER1_PINAPORT           GPIOA
#define ENCODER1_PINASOURCE        	GPIO_PinSource0
#define ENCODER1_PINB               GPIO_Pin_1
#define ENCODER1_PINBPORT           GPIOA
#define ENCODER1_PINBSOURCE        	GPIO_PinSource1
#define ENCODER1_TIMx_CH1           TIM_Channel_1     /* [修正] 原 TIM_CHANNEL_1 */
#define ENCODER1_TIMx_CH2           TIM_Channel_2     /* [修正] 原 TIM_CHANNEL_2 */
#define ENCODER1_AF	       	      	GPIO_AF_TIM5      /* AF2, 编码器GPIO需配复用输入 */
#define ENCODER1_MODE               TIM_EncoderMode_TI12  /* AB双沿计数(x4) */
#define ENCODER1_FILTER             0x0F              /* 数字滤波, 抑制毛刺 */
#define ENCODER1_CH1_POLARITY       TIM_ICPolarity_Falling 
#define ENCODER1_CH2_POLARITY       TIM_ICPolarity_Rising 
#define ENCODER1_PRESCALER          TIM_ICPSC_DIV1
#define ENCODER1_ARR                0xFFFFFFFF        /* TIM5为32位, 满量程防溢出 */

/* ======================== 编码器2 (TIM2, PA5/PB3) ======================== */
#define ENCODER2_TIMx               TIM2
#define ENCODER2_PINA               GPIO_Pin_5
#define ENCODER2_PINAPORT           GPIOA
#define ENCODER2_PINASOURCE        	GPIO_PinSource5
#define ENCODER2_PINB               GPIO_Pin_3
#define ENCODER2_PINBPORT           GPIOB
#define ENCODER2_PINBSOURCE        	GPIO_PinSource3
#define ENCODER2_TIMx_CH1           TIM_Channel_1     /* [修正] 原 TIM_CHANNEL_1 */
#define ENCODER2_TIMx_CH2           TIM_Channel_2     /* [修正] 原 TIM_CHANNEL_2 */
#define ENCODER2_AF	             	GPIO_AF_TIM2
#define ENCODER2_MODE               TIM_EncoderMode_TI12
#define ENCODER2_FILTER             0x0F
#define ENCODER2_CH1_POLARITY       TIM_ICPolarity_Rising 
#define ENCODER2_CH2_POLARITY       TIM_ICPolarity_Rising 
#define ENCODER2_PRESCALER          TIM_ICPSC_DIV1
#define ENCODER2_ARR                0xFFFFFFFF        /* TIM2同为32位 */

/* ======================== I2C1 (OLED + QMI8658) ======================== */
#define I2Cx                        I2C1
#define I2Cx_SCL                    GPIO_Pin_6        /* PB6 */
#define I2Cx_SDA                    GPIO_Pin_7        /* PB7 (原注释PB6有误) */
#define I2Cx_GPIO                   GPIOB
#define I2Cx_GPIO_PUPD              GPIO_PuPd_UP
#define I2Cx_AF                     GPIO_AF_I2C1      /* AF4 */
#define I2Cx_PIN_SOURCE_SCL         GPIO_PinSource6
#define I2Cx_PIN_SOURCE_SDA         GPIO_PinSource7
#define I2Cx_CLOCK_SPEED            400000            /* 400kHz Fast Mode */
#define I2Cx_MODE                   I2C_Mode_I2C
#define I2Cx_DUTYCYCLE              I2C_DutyCycle_16_9  /* [修正] 400kHz Fast Mode 用 16/9；原 _2 仅用于 <=100kHz */
#define I2Cx_OWNADDRESSL            0x00
#define I2Cx_ACK                    I2C_Ack_Enable
#define I2Cx_ACKNOWLEDGEADDRESS     I2C_AcknowledgedAddress_7bit
#define I2Cx_OLED_ADDRESS           0x3C              /* SSD1306 (7-bit addr) */
#define I2Cx_QMI8658_ADDRESS        0x6B              /* QMI8658 (7-bit addr) */

/* ======================== USART2 (蓝牙透传, PA2-TX / PA3-RX) ======================== */
#define UARTx                       USART2
#define UARTx_RXPIN                 GPIO_Pin_3
#define UARTx_RXPORT                GPIOA
#define UARTx_TXPIN                 GPIO_Pin_2
#define UARTx_TXPORT                GPIOA
#define UARTx_AF                    GPIO_AF_USART2    /* AF7 */
#define UARTx_PIN_SOURCE_TX         GPIO_PinSource2
#define UARTx_PIN_SOURCE_RX         GPIO_PinSource3
#define UARTx_BAUDRATE              115200            /* 蓝牙HC-05/BLE默认波特率 */
#define UARTx_WORDLENTH             USART_WordLength_8b
#define UARTx_STOPBITS              USART_StopBits_1
#define UARTx_PARITY                USART_Parity_No
#define UARTx_MODE                  USART_Mode_Tx | USART_Mode_Rx
#define UARTx_HARDWAREFLOWCONTROL   USART_HardwareFlowControl_None
#define UARTx_IRQn                  USART2_IRQn       /* NVIC中断号, 接收中断必需 */
#define UARTx_RCC_APBxPERIPH        RCC_APB1Periph_USART2  /* [修正] 原 RCC_APB1ENR / RCC_APB1ENR_USART2EN 为 HAL 写法 */
/* 原 UARTx_RCC_BIT 删除：标准库用 RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE) */

/* ======================== 按键 EXTI ======================== */
#define KEY1_PORT       GPIOC
#define KEY1_PIN        GPIO_Pin_15
#define KEY1_LINE       EXTI_Line15
#define KEY1_PORT_SOURCE EXTI_PortSourceGPIOC
#define KEY1_PIN_SOURCE EXTI_PinSource15

#define KEY2_PORT       GPIOB
#define KEY2_PIN        GPIO_Pin_8
#define KEY2_LINE       EXTI_Line8
#define KEY2_PORT_SOURCE EXTI_PortSourceGPIOB
#define KEY2_PIN_SOURCE EXTI_PinSource8

#define KEY3_PORT       GPIOA
#define KEY3_PIN        GPIO_Pin_6
#define KEY3_LINE       EXTI_Line6
#define KEY3_PORT_SOURCE EXTI_PortSourceGPIOA
#define KEY3_PIN_SOURCE EXTI_PinSource6

#define KEY4_PORT       GPIOB
#define KEY4_PIN        GPIO_Pin_2
#define KEY4_LINE       EXTI_Line2
#define KEY4_PORT_SOURCE EXTI_PortSourceGPIOB
#define KEY4_PIN_SOURCE EXTI_PinSource2

void HW_Init(void);

#endif /* __HW_CONFIG_H */
