#ifndef __WORKS_H
#define __WORKS_H
#include "stm32f4xx.h"
#include <stdbool.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "HW_Config.h"
#include "OLED.h"
#include "QMI8658.h"
#include "manager.h"
#include "Soft_WWDG.h"
#include "pid.h"
//任务所需中间量，业务层数据格式，函数等的集中定义
extern TaskHandle_t LED_light;
extern TaskHandle_t Task_ctrl;
extern TaskHandle_t Task_OLEDDisplay;
//extern Queue_Typedef Queue_IMUData;
extern QueueHandle_t Queue_IMUDataToDisplay;
extern QueueHandle_t Queue_IMUZbDataToDisplay;
extern QueueHandle_t Queue_IMUDataToPostCtrl;
extern QueueHandle_t Queue_PostCmdToMotor;
extern QueueHandle_t Queue_PostCmdToDisplay;
extern QueueHandle_t Queue_LMotorCmdToDisplay;
extern QueueHandle_t Queue_RMotorCmdToDisplay;
extern QueueHandle_t Queue_PostTargetToDisplay;


void Works_Init(void);


void LED_light_Fuc(void* pvParameters);
void LED_HW_Init(void);


void Task_ctrl_Fuc(void* pvParameters);

void Task_OLEDDisplay_Fuc(void* pvParameters);
//void OLED_Register(void);
void Task_I2CPushStep_Fuc(void* pvParameters);//改中断了

void Task_QMI8658Read_Fuc(void* pvParameters);

//按键比较特殊，没有独立任务，所有逻辑中断内完成

//软件看门狗轮询
void Task_SoftDogs_Fuc(void* pvParameters);

//电机控制任务
void Task_MotorControl_Fuc(void* pvParameters);

//姿态控制任务
void Task_PostureCtrl_Fuc(void* pvParameters);

#endif
