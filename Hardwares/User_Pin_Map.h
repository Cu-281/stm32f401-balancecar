#ifndef __UASER_PIN_MAP_H
#define __UASER_PIN_MAP_H
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include "stm32f4_common.h"
#define MAX_PIN_NUM 16
//引脚中断动作枚举与宏推算
typedef enum {
    EDGE_DISABLE  = 0,
    EDGE_RISE     = EXTI_Trigger_Rising,
    EDGE_FALL     = EXTI_Trigger_Falling,
    EDGE_RISE_FALL = EXTI_Trigger_Rising_Falling
} Pin_Interrupt_mode;

typedef enum {
    HW_TYPE_NONE    = 0,
    HW_TYPE_ENCODER = 1,
    HW_TYPE_MOTOR,
    HW_TYPE_SENSOR,
    HW_TYPE_I2C,
    HW_TYPE_UART,
    HW_TYPE_KEY
} HW_TYPES;

static const uint8_t Needed_Pins[] = {
    [HW_TYPE_NONE]    = 0,
    [HW_TYPE_ENCODER] = 2,
    [HW_TYPE_MOTOR]   = 3,
    [HW_TYPE_SENSOR]  = 8,
    [HW_TYPE_I2C]     = 2,
    [HW_TYPE_UART]    = 2,
    [HW_TYPE_KEY]     = 1
};

typedef enum {
    PORT_INDEX_GPIOA = 0,
    PORT_INDEX_GPIOB = 1,
	PORT_INDEX_GPIOC,
	PORT_INDEX_GPIOD,
	PORT_INDEX_GPIOE,
	PORT_INDEX_GPIOF,
	PORT_INDEX_GPIOG,
	PORT_INDEX_GPIOH,
	PORT_INDEX_GPIOI,
	PORT_INDEX_MAX
} PORT_INDEX;

static inline PORT_INDEX Port_to_Index(SH_GPIO_Port* port) {
	PORT_INDEX portindex = 0xFF;
	if		(port == GPIOA) portindex = PORT_INDEX_GPIOA;
    else if (port == GPIOB) portindex = PORT_INDEX_GPIOB;
	else if (port == GPIOC) portindex = PORT_INDEX_GPIOC;
	else if (port == GPIOD) portindex = PORT_INDEX_GPIOD;
	else if (port == GPIOE) portindex = PORT_INDEX_GPIOE;
	else if (port == GPIOF) portindex = PORT_INDEX_GPIOF;
	else if (port == GPIOG) portindex = PORT_INDEX_GPIOG;
	else if (port == GPIOH) portindex = PORT_INDEX_GPIOH;
	else if (port == GPIOI) portindex = PORT_INDEX_GPIOI;
    return portindex;
}

/* 全局数组 —— 声明，定义放在某个 .c 中 */
extern uint8_t Pin_to_HW[PORT_INDEX_MAX][MAX_PIN_NUM];

/* ---- 内联访问函数 ---- */
static inline uint8_t Get_Pin_status(uint8_t portindex, uint8_t pin_num) {
    if (portindex < PORT_INDEX_MAX && pin_num < MAX_PIN_NUM)
        return Pin_to_HW[portindex][pin_num];
    return 1;   // 越界时返回非零（当作故障状态）
}

static inline uint8_t Get_HW_index_from_Pin(uint8_t portindex, uint8_t pin_num) {
    if (portindex < PORT_INDEX_MAX && pin_num < MAX_PIN_NUM)
        return Get_Pin_status(portindex, pin_num) & 0x0FU;
    return 0x10;
}

static inline uint8_t Get_HW_TYPE_from_Pin(uint8_t portindex, uint8_t pin_num) {
    if (portindex < PORT_INDEX_MAX && pin_num < MAX_PIN_NUM)
        return (Get_Pin_status(portindex, pin_num) & 0xF0U) >> 4;
    return 0x10;
}

static inline bool is_Pin_Free(uint8_t portindex, uint8_t pin_num) {
    if (portindex < PORT_INDEX_MAX && pin_num < MAX_PIN_NUM)
        return Get_Pin_status(portindex, pin_num) == 0;
    return false;   // 越界当作不空闲
}

static inline void Free_Pin(uint8_t portindex, uint8_t pin_num) {
    if (portindex < PORT_INDEX_MAX && pin_num < MAX_PIN_NUM)
        Pin_to_HW[portindex][pin_num] = 0;
}

/* 引脚注册 —— 声明，实现在 .c 中 */
uint8_t Pin_Register(SH_GPIO_Port* port, uint8_t pin_num,
                    HW_TYPES HW_TYPE, uint8_t HW_index);


#endif
