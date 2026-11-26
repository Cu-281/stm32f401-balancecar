#ifndef __KEY_H
#define __KEY_H

#include "stm32f4xx.h"
#include "SH_clock.h"
#include "SH_gpio.h"
#include "User_Pin_Map.h"
#include "EXTI_Manager.h"
#include <stdlib.h>
#include <stdbool.h>

#ifndef MAX_KEY_NUM
#define MAX_KEY_NUM 16   // 最大支持16个独立按键（每个EXTI线一个）
#endif

typedef void (*key_callback)(void);

typedef struct {
    SH_GPIO_Port* port;
    uint16_t pinmask;          // 必须为单引脚（如 GPIO_Pin_0）
    key_callback callback_fac;
} Key_Handle;

typedef Pin_Interrupt_mode Key_INT_mode;  // EDGE_RISE, EDGE_FALL, EDGE_RISE_FALL

/**
 * @brief 初始化按键（每个EXTI线仅能注册一个按键）
 * @param key            按键句柄
 * @param port           GPIO端口（GPIOA/B/C...）
 * @param pinmask        引脚掩码（必须为单bit，如 GPIO_Pin_0）
 * @param callback_fac   中断回调函数
 * @param mode           触发边沿
 * @param status         true=使能中断, false=禁用
 * @return true=成功, false=失败（引脚冲突或参数错误）
 */
bool Key_Init(Key_Handle* key, SH_GPIO_Port* port, uint16_t pinmask,
              key_callback callback_fac, Key_INT_mode mode, bool status);

/**
 * @brief 使能按键中断（设置EXTI_IMR）
 */
void Key_Enable(Key_Handle* key);

/**
 * @brief 禁用按键中断（清除EXTI_IMR）
 */
void Key_Disable(Key_Handle* key);

/**
 * @brief 统一中断分发函数（由所有EXTI中断向量调用）
 * @note  内部根据EXTI_PR寄存器O(1)查找触发源并执行回调
 */
void Key_INT_Handler(uint16_t dependingmask);

#endif
