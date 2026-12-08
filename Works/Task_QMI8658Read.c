#include "Works.h"
#include "queue.h"
#define IIRA 0.01f
extern I2C_DriverHandle* I2C_Driver1;
QMI8658_Driver* IMU1;
QMI8658_RawData data;
void QMI8658_WriteReg(uint8_t dev_addr, const uint8_t* data, uint16_t len){
	if(len >= MAX_DATANUM){return;}
	FrameHandle_t h = {
		.FrameHead = 0,
		.FrameTail = 0,
		.DataNum = len,
		.SendMask = FRAME_SEND_RAW,
		.CheckPoly = 0,
		.CheckType = FRAME_CHECK_XOR8
	}; 
	DataFrame_t f;
	if(!DataFrame_Creat(&f,&h)){return;}
	if(!DataFrame_SetData(&f, data,0, len)){return;}
	//I2C_WriteFrameBlocking(I2C_Driver1,I2Cx_OLED_ADDRESS,f,1000);
	I2C_WriteFrame(I2C_Driver1,dev_addr,f);
}

void QMI8658_ReadRegs(uint8_t dev_addr, uint8_t reg_addr, uint8_t len){
	if(len == 0 || len >= MAX_DATANUM){return;}
	FrameHandle_t h = {
		.FrameHead = 0,
		.FrameTail = 0,
		.DataNum = len,
		.SendMask = FRAME_SEND_RAW,
		.CheckPoly = 0,
		.CheckType = FRAME_CHECK_XOR8
	};
	I2C_Read(I2C_Driver1,dev_addr,&h,&reg_addr,1);
}

bool QMI8658_Poll(uint8_t* buf, uint8_t len){
	if(len > QMI8658_RAW_DATA_LEN){return false;}
	I2C_Frame t;
	if(!I2C_RX_NextFrame_Valid(I2C_Driver1,&t)){return false;}
	if(!I2C_RXFrameOut(I2C_Driver1,&t)){return false;}
	memcpy(buf,&(t.base.Datas[0]),len);
	return true;
}

bool QMI8658_IsBusy_Buf(void){
	return I2C_IsBUSY(I2C_Driver1);
}

void Task_QMI8658Read_Fuc(void* pvParameters){
	IMU1 = QMI8658_Config(I2Cx_QMI8658_ADDRESS,
                               QMI8658_WriteReg,
                               QMI8658_ReadRegs,
                               QMI8658_Poll,
                               NULL);
	data.ax = 0;
	data.ay = 0;
	data.az = 0;
	data.gx = 0;
	data.gy = 0;
	data.gz = 0;
	QMI8658_Init(IMU1);
	while(1){
		if(I2C_TXFull(I2C_Driver1)){vTaskDelay(pdMS_TO_TICKS(2));}
		if(!QMI8658_RequestSample(IMU1)){
			vTaskDelay(pdMS_TO_TICKS(2));
		}
		if(!QMI8658_SamplePoll(IMU1)){
			vTaskDelay(pdMS_TO_TICKS(2));
		}
		if(IMU1->ready){
			data.ax = (int16_t)((1 - IIRA) * (int16_t)data.ax) + (IIRA * (int16_t)(IMU1->data.ax));
			data.ay = (int16_t)((1 - IIRA) * (int16_t)data.ay) + (IIRA * (int16_t)(IMU1->data.ay));
			data.az = (int16_t)((1 - IIRA) * (int16_t)data.az) + (IIRA * (int16_t)(IMU1->data.az));
			data.gx = (int16_t)((1 - IIRA) * (int16_t)data.gx) + (IIRA * (int16_t)(IMU1->data.gx));
			data.gy = (int16_t)((1 - IIRA) * (int16_t)data.gy) + (IIRA * (int16_t)(IMU1->data.gy));
			data.gz = (int16_t)((1 - IIRA) * (int16_t)data.gz) + (IIRA * (int16_t)(IMU1->data.gz));
			xQueueOverwrite(Queue_IMUData,&(data));
		}
//		Queue_Add(&Queue_IMUData,&(IMU1->data.ax));
		
		vTaskDelay(pdMS_TO_TICKS(2));
	}
}






