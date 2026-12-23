#include "Works.h"
#include "HW_Config.h"
/*RTOS相关对象和任务初始化*/
//TaskHandle_t LED_light = NULL;
//TaskHandle_t Task_ctrl = NULL;
TaskHandle_t OLED_Display = NULL;
TaskHandle_t Task_QMI8658Read = NULL;
//TaskHandle_t Task_I2C_PushStep = NULL;
TaskHandle_t Task_SoftDogs = NULL;
TaskHandle_t Task_MotorControl = NULL;
TaskHandle_t Task_PostureCtrl = NULL;

QueueHandle_t Queue_IMUDataToDisplay;
QueueHandle_t Queue_IMUZbDataToDisplay;
QueueHandle_t Queue_IMUDataToPostCtrl;
QueueHandle_t Queue_PostCmdToMotor;
QueueHandle_t Queue_PostCmdToDisplay;
QueueHandle_t Queue_LMotorCmdToDisplay;
QueueHandle_t Queue_RMotorCmdToDisplay;
QueueHandle_t Queue_PostTargetToDisplay;
uint16_t Queue_IMUData_Buf[4];
void Works_Init(void)
{
	HW_Init();
	Queue_IMUDataToDisplay = xQueueCreate(1,sizeof(QMI8658_RawData));
	Queue_IMUZbDataToDisplay = xQueueCreate(1,sizeof(int16_t));
	Queue_IMUDataToPostCtrl = xQueueCreate(1,sizeof(QMI8658_RawData));
	Queue_PostCmdToMotor = xQueueCreate(1,sizeof(int16_t));
	Queue_PostCmdToDisplay = xQueueCreate(1,sizeof(int16_t));
	Queue_LMotorCmdToDisplay = xQueueCreate(1,sizeof(int16_t));
	Queue_RMotorCmdToDisplay = xQueueCreate(1,sizeof(int16_t));
	Queue_PostTargetToDisplay = xQueueCreate(1,sizeof(int16_t));
	uint32_t f = 0;
	f = xTaskCreate(Task_OLEDDisplay_Fuc,"OLED_Display",256,NULL,2,&OLED_Display);
	while(f != pdPASS){}
	f = xTaskCreate(Task_QMI8658Read_Fuc,"Task_QMI8658Read",256,NULL,1,&Task_QMI8658Read);
	while(f != pdPASS){}
	f = xTaskCreate(Task_SoftDogs_Fuc,"Task_SoftDogs",256,NULL,1,&Task_SoftDogs);
	while(f != pdPASS){}
	f = xTaskCreate(Task_MotorControl_Fuc,"Task_MotorControl",256,NULL,1,&Task_MotorControl);
	while(f != pdPASS){}
	f = xTaskCreate(Task_PostureCtrl_Fuc,"Task_PostureCtrl",256,NULL,1,&Task_PostureCtrl);
	while(f != pdPASS){}
}