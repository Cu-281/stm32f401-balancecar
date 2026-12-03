#include "Works.h"
extern I2C_DriverHandle* I2C_Driver1;
void Task_I2CPushStep_Fuc(void* pvParameters){
	while(1){
		I2C_PushStep(I2C_Driver1);
		vTaskDelay(10);
	}
}
