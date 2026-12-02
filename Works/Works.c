#include "Works.h"
#include "HW_Config.h"
TaskHandle_t LED_light = NULL;
TaskHandle_t Task_ctrl = NULL;
TaskHandle_t OLED_Display = NULL;

void Works_Init(void)
{
	HW_Init();
	uint32_t f = xTaskCreate(Task_OLEDDisplay_Fuc,"OLED_Display",256,NULL,1,&OLED_Display);
	while(f != pdPASS){}
	f = xTaskCreate(LED_light_Fuc,"LED_light",256,NULL,1,&LED_light);
	while(f != pdPASS){}	
	/*xTaskCreate(LED_light_Fuc,"LED_light",256,NULL,1,&LED_light);
	while(f != pdPASS){}
	f = xTaskCreate(Task_ctrl_Fuc,"Task_ctrl",128,NULL,3,&Task_ctrl);
	while(f != pdPASS){}*/
	//vTaskSuspend(OLED_Display);
}