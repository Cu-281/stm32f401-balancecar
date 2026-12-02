#include "Works.h"
OLED_Driver* OLED1;
extern I2C_DriverHandle* I2C_Driver1;
void OLED_SendBuf(uint8_t ctrl, const uint8_t* data, const uint16_t len){
	FrameHandle_t h = {
		.FrameHead = ctrl,
		.FrameTail = 0,
		.DataNum = len,
		.SendMask = FRAME_FIELD_HEAD,
		.CheckPoly = 0,
		.CheckType = FRAME_CHECK_XOR8
	}; 
	DataFrame_t f;
	if(!DataFrame_Creat(&f,&h)){return;}
	if(!DataFrame_SetData(&f, data,0, len)){return;}
	I2C_WriteFrame(I2C_Driver1,I2Cx_OLED_ADDRESS,f);
}

void Task_OLEDDisplay_Fuc(void* pvParameters){
	OLED1 = OLED_Config(I2Cx_OLED_ADDRESS,
                         OLED_SendBuf,
                         NULL);
	OLED_Init(OLED1);
	uint32_t t = 0;
	while(1){
		I2C_PushStep(I2C_Driver1);
		if(pdTICKS_TO_MS(xTaskGetTickCount()) - t >= 1000){
			t = pdTICKS_TO_MS(xTaskGetTickCount());
			OLED_ShowNum(OLED1,0,0,t/1000,5);
			OLED_Refresh(OLED1);
		}
	}
}