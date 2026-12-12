#include "Works.h"
#include "HW_Config.h"
/*RTOS相关对象和任务初始化*/
TaskHandle_t LED_light = NULL;
TaskHandle_t Task_ctrl = NULL;
TaskHandle_t OLED_Display = NULL;
TaskHandle_t Task_QMI8658Read = NULL;
TaskHandle_t Task_I2C_PushStep = NULL;
TaskHandle_t Task_SoftDogs = NULL;

QueueHandle_t Queue_IMUData;
QueueHandle_t Queue_IMUZbData;
uint16_t Queue_IMUData_Buf[4];
void Works_Init(void)
{
	HW_Init();
	Queue_IMUData = xQueueCreate(1,sizeof(QMI8658_RawData));
	Queue_IMUZbData = xQueueCreate(1,sizeof(int16_t));
	uint32_t f = 0;
	f = xTaskCreate(Task_OLEDDisplay_Fuc,"OLED_Display",256,NULL,1,&OLED_Display);
	while(f != pdPASS){}
	f = xTaskCreate(Task_QMI8658Read_Fuc,"Task_QMI8658Read",256,NULL,1,&Task_QMI8658Read);
	while(f != pdPASS){}
	f = xTaskCreate(Task_SoftDogs_Fuc,"Task_SoftDogs",256,NULL,1,&Task_SoftDogs);
	while(f != pdPASS){}
}