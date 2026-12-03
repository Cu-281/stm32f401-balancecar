#include "Works.h"
#include "HW_Config.h"
/*RTOS相关对象和任务初始化*/
TaskHandle_t LED_light = NULL;
TaskHandle_t Task_ctrl = NULL;
TaskHandle_t OLED_Display = NULL;
TaskHandle_t Task_QMI8658Read = NULL;
TaskHandle_t Task_I2C_PushStep = NULL;

QueueHandle_t Queue_IMUData;
uint16_t Queue_IMUData_Buf[4];
void Works_Init(void)
{
	HW_Init();
//	Queue_Init(&Queue_IMUData,Queue_IMUData_Buf,4,sizeof(uint16_t));
	Queue_IMUData = xQueueCreate(1,sizeof(QMI8658_RawData));
	uint32_t f = 0;
	f = xTaskCreate(Task_OLEDDisplay_Fuc,"OLED_Display",256,NULL,1,&OLED_Display);
	while(f != pdPASS){}
//	f = xTaskCreate(Task_I2CPushStep_Fuc,"Task_I2C_PushStep",256,NULL,1,&Task_I2C_PushStep);
//	while(f != pdPASS){}
	f = xTaskCreate(Task_QMI8658Read_Fuc,"Task_QMI8658Read",256,NULL,1,&Task_QMI8658Read);
	while(f != pdPASS){}
	f = xTaskCreate(LED_light_Fuc,"LED_light",256,NULL,1,&LED_light);
	while(f != pdPASS){}
//	f = xTaskCreate(Task_ctrl_Fuc,"Task_ctrl",128,NULL,3,&Task_ctrl);
//	while(f != pdPASS){}
//	vTaskSuspend(OLED_Display);
}