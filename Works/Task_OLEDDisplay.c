#include "PageManage.h"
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
	//I2C_WriteFrameBlocking(I2C_Driver1,I2Cx_OLED_ADDRESS,f,1000);
	I2C_WriteFrame(I2C_Driver1,OLED1->i2c_addr,f);
}

bool OLED_IsBusy_Buf(void){
	return I2C_IsBUSY(I2C_Driver1);
}

void Task_OLEDDisplay_Fuc(void* pvParameters){
	OLED1 = OLED_Config(I2Cx_OLED_ADDRESS,
                         OLED_SendBuf,
                         NULL,
						OLED_IsBusy_Buf);
	OLED_Init(OLED1);
	Page_Init_t();
	while(1){
		PageRefresh();
		vTaskDelay(pdMS_TO_TICKS(20));
	}
}
