#include "Works.h"
SoftWWDG_Config WWDGcfg1;
SoftWWDG_Handle* Key1Delay;
SoftWWDG_Handle* Key2Delay;
extern Manager_TypeDef PageManager;

uint32_t KeyDelay_timebase_callback(void)
{
	return pdTICKS_TO_MS(xTaskGetTickCountFromISR());
}

void Key1Delay_timeout_callback(void* arg){
	if(!SH_GPIO_ReadPins(GPIOC,GPIO_Pin_15)){
		Module_SetNext(&PageManager);
	}
}

void Key2Delay_timeout_callback(void* arg){
	if(!SH_GPIO_ReadPins(GPIOB,GPIO_Pin_8)){
		Module_SetNext(&PageManager);
	}
}

void Task_SoftDogs_Fuc(void* pvParameters){
	WWDGcfg1.avg = NULL;
	WWDGcfg1.mode = SOFTWWDG_TRIGGERMODE_SINGLE;
	WWDGcfg1.timebase = KeyDelay_timebase_callback;
	WWDGcfg1.timeouttick = 30;
	Key1Delay = SoftWWDG_Init(&WWDGcfg1,Key1Delay_timeout_callback,false);
	WWDGcfg1.timeouttick = 30;
	Key2Delay = SoftWWDG_Init(&WWDGcfg1,Key2Delay_timeout_callback,false);
	while(1){
		SoftWWDG_Check();
		vTaskDelay(pdMS_TO_TICKS(1));
	}
}
