#include "PageManage.h"
Manager_TypeDef PageManager;
static QMI8658_RawData data;
/*第一页*/
Module_TypeDef Page1;
static uint32_t t = 0;
//static uint32_t k = 0;
//static uint32_t time = 0;


void Page1_Init(void){
	OLED_Clear(OLED1);
	OLED_ShowNum(OLED1,0,0,t/1000,6);
	OLED_ShowNum(OLED1,0,14,1,2);
	OLED_ShowString(OLED1,1,0,"ax:");
	OLED_ShowString(OLED1,2,0,"ay:");
	OLED_ShowString(OLED1,3,0,"az:");
}

void Page1_Refresh(void){
	xQueueReceive(Queue_IMUData,&data,0);
//	data = IMU1->data;
//	Queue_Out(&Queue_IMUData,&data);
	t = pdTICKS_TO_MS(xTaskGetTickCount());
	OLED_ShowNum(OLED1,0,0,t/1000,5);
//	time++;
//	OLED_ShowNum(OLED1,1,0,time,5);
	OLED_ShowSignedNum(OLED1,1,3,(int16_t)data.ax,5);
	OLED_ShowSignedNum(OLED1,2,3,(int16_t)data.ay,5);
	OLED_ShowSignedNum(OLED1,3,3,(int16_t)data.az,5);
//	OLED_ShowSignedNum(OLED1,1,10,(int16_t)data.gx,5);
//	OLED_ShowSignedNum(OLED1,2,10,(int16_t)data.gy,5);
//	OLED_ShowSignedNum(OLED1,3,10,(int16_t)data.gz,5);
	OLED_Refresh(OLED1);
//	vTaskDelay(pdMS_TO_TICKS(20));
}

void Page1_Exit(void){
	OLED_Clear(OLED1);
}

/*第二页*/
Module_TypeDef Page2;

void Page2_Init(void){
	OLED_Clear(OLED1);
	OLED_ShowNum(OLED1,0,14,2,2);
	OLED_ShowString(OLED1,1,0,"gx:");
	OLED_ShowString(OLED1,2,0,"gy:");
	OLED_ShowString(OLED1,3,0,"gz:");
}

void Page2_Refresh(void){
	xQueueReceive(Queue_IMUData,&data,0);
	OLED_ShowSignedNum(OLED1,1,3,(int16_t)data.gx,5);
	OLED_ShowSignedNum(OLED1,2,3,(int16_t)data.gy,5);
	OLED_ShowSignedNum(OLED1,3,3,(int16_t)data.gz,5);
	OLED_Refresh(OLED1);
//	vTaskDelay(pdMS_TO_TICKS(20));
}

void Page2_Exit(void){
	OLED_Clear(OLED1);
}

void Page_Init_t(void){
	if(	!Manager_Init(&PageManager) ) {while(1){__NOP();}}
	if(	!Module_Init(&Page1,Page1_Init,Page1_Refresh,Page1_Exit) ) {while(1){__NOP();}}
	if(	!Module_Register(&PageManager,&Page1) ) {while(1){__NOP();}}
	if(	!Module_Init(&Page2,Page2_Init,Page2_Refresh,Page2_Exit) ) {while(1){__NOP();}}
	if(	!Module_Register(&PageManager,&Page2) ) {while(1){__NOP();}}
}







