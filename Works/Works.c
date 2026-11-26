#include "Works.h"

TaskHandle_t LED_light = NULL;
TaskHandle_t Task_ctrl = NULL;

void Works_Init(void)
{
	uint32_t f = xTaskCreate(LED_light_Fuc,"LED_light",256,NULL,1,&LED_light);
	while(f != pdPASS){}
	f = xTaskCreate(Task_ctrl_Fuc,"Task_ctrl",128,NULL,3,&Task_ctrl);
	while(f != pdPASS){}
	vTaskSuspend(LED_light);
}