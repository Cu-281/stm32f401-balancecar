#ifndef __WORKS_H
#define __WORKS_H
#include "stm32f4xx.h"
#include <stdbool.h>
#include "FreeRTOS.h"
#include "task.h"
#include "SH_gpio.h"
#include "SH_clock.h"
#include "SH_tim.h"
extern TaskHandle_t LED_light;
extern TaskHandle_t Task_ctrl;
void Works_Init(void);


void LED_light_Fuc(void* pvParameters);
void LED_HW_Init(void);


void Task_ctrl_Fuc(void* pvParameters);

#endif
