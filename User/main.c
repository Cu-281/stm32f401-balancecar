#include "stm32f4xx.h"
#include "Start.h"
#include <stdbool.h>
#include "FreeRTOS.h"
#include "task.h"
#include "SH_gpio.h"
#include "Works.h"
#include "KeysEvent.h"

int main(void)
{
	//SystemClock_Config_HSI();
	LED_HW_Init();
	Works_Init();
	Keys_Config();
	vTaskStartScheduler();
	while(1) {
		
	}
}

void vApplicationStackOverflowHook( TaskHandle_t xTask, char * pcTaskName )
{
    ( void ) xTask;
    ( void ) pcTaskName;
    for( ;; );   // 或执行错误处理
}