#ifndef __WORKS_H
#define __WORKS_H
#include "stm32f4xx.h"
#include <stdbool.h>
#include "FreeRTOS.h"
#include "task.h"
#include "HW_Config.h"
#include "OLED.h"
extern TaskHandle_t LED_light;
extern TaskHandle_t Task_ctrl;
extern TaskHandle_t Task_OLEDDisplay;
void Works_Init(void);


void LED_light_Fuc(void* pvParameters);
void LED_HW_Init(void);


void Task_ctrl_Fuc(void* pvParameters);

void Task_OLEDDisplay_Fuc(void* pvParameters);
//void OLED_Register(void);

#endif
