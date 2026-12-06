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
//	static uint32_t t = 0;
//	static uint32_t k = 0;
//	static uint32_t time = 0;
//	static QMI8658_RawData data;
//	OLED_ShowNum(OLED1,0,0,t/1000,5);
	//OLED_ShowNum(OLED1,1,0,0,5);
	//OLED_ShowNum(OLED1,2,0,0,10);
	while(1){
//		xQueueReceive(Queue_IMUData,&data,0);
//		data = IMU1->data;
//		Queue_Out(&Queue_IMUData,&data);
//		t = pdTICKS_TO_MS(xTaskGetTickCount());
//		OLED_ShowNum(OLED1,0,0,t/1000,5);
//		time++;
//		OLED_ShowNum(OLED1,1,0,time,5);
//		OLED_ShowSignedNum(OLED1,1,0,(int16_t)data.ax,5);
//		OLED_ShowSignedNum(OLED1,2,0,(int16_t)data.ay,5);
//		OLED_ShowSignedNum(OLED1,3,0,(int16_t)data.az,5);
//		OLED_ShowSignedNum(OLED1,1,10,(int16_t)data.gx,5);
//		OLED_ShowSignedNum(OLED1,2,10,(int16_t)data.gy,5);
//		OLED_ShowSignedNum(OLED1,3,10,(int16_t)data.gz,5);
//		OLED_Refresh(OLED1);
		PageRefresh();
		vTaskDelay(pdMS_TO_TICKS(20));
	}
}
