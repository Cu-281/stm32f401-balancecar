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
	OLED_ShowNum(OLED1,0,0,t/1000,5);
	OLED_ShowNum(OLED1,0,14,1,2);
	OLED_ShowString(OLED1,1,0,"ax:");
	OLED_ShowString(OLED1,2,0,"ay:");
	OLED_ShowString(OLED1,3,0,"az:");
}

void Page1_Refresh(void){
	xQueueReceive(Queue_IMUDataToDisplay,&data,0);
	t = pdTICKS_TO_MS(xTaskGetTickCount());
	OLED_ShowNum(OLED1,0,0,t/1000,5);
	OLED_ShowSignedNum(OLED1,1,3,(int16_t)data.ax,5);
	OLED_ShowSignedNum(OLED1,2,3,(int16_t)data.ay,5);
	OLED_ShowSignedNum(OLED1,3,3,(int16_t)data.az,5);
	OLED_Refresh(OLED1);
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
	xQueueReceive(Queue_IMUDataToDisplay,&data,0);
	OLED_ShowSignedNum(OLED1,0,0,ENCODER1_TIMx->CNT,5);
	OLED_ShowSignedNum(OLED1,0,7,ENCODER2_TIMx->CNT,5);
	t = pdTICKS_TO_MS(xTaskGetTickCount());
	OLED_ShowNum(OLED1,3,10,t/1000,5);
	OLED_ShowSignedNum(OLED1,1,3,(int16_t)data.gx,5);
	OLED_ShowSignedNum(OLED1,2,3,(int16_t)data.gy,5);
	OLED_ShowSignedNum(OLED1,3,3,(int16_t)data.gz,5);
	OLED_Refresh(OLED1);
//	vTaskDelay(pdMS_TO_TICKS(20));
}

void Page2_Exit(void){
	OLED_Clear(OLED1);
}

/*第三页*/
Module_TypeDef Page3;

void Page3_Init(void){
	OLED_Clear(OLED1);
	OLED_ShowNum(OLED1,0,14,3,2);
	OLED_ShowString(OLED1,1,0,"zbx:");
	OLED_ShowString(OLED1,2,0,"zby:");
	OLED_ShowString(OLED1,3,0,"zbz:");
}

void Page3_Refresh(void){
	xQueueReceive(Queue_IMUZbDataToDisplay,&data.gx,0);
	
	OLED_ShowNum(OLED1,0,0,TIM1->CCR1,5);
	OLED_ShowNum(OLED1,0,7,TIM1->CCR2,5);
	OLED_ShowSignedNum(OLED1,1,4,(int16_t)data.gx,5);
	OLED_ShowSignedNum(OLED1,2,4,(int16_t)data.gy,5);
	OLED_ShowSignedNum(OLED1,3,4,(int16_t)data.gz,5);
	OLED_Refresh(OLED1);
//	vTaskDelay(pdMS_TO_TICKS(20));
}

void Page3_Exit(void){
	OLED_Clear(OLED1);
}

/*第四页*/
Module_TypeDef Page4;
int16_t T = 0,P = 0,L = 0,R = 0;
void Page4_Init(void){
	OLED_Clear(OLED1);
	OLED_ShowNum(OLED1,0,14,4,2);
	OLED_ShowString(OLED1,1,0,"P:");
	OLED_ShowString(OLED1,2,0,"L:");
	OLED_ShowString(OLED1,3,0,"R:");
}

void Page4_Refresh(void){
	xQueueReceive(Queue_PostCmdToDisplay,&P,0);
	xQueueReceive(Queue_LMotorCmdToDisplay,&L,0);
	xQueueReceive(Queue_RMotorCmdToDisplay,&R,0);
	xQueueReceive(Queue_PostTargetToDisplay,&T,0);
	
//	OLED_ShowNum(OLED1,0,0,TIM1->CCR1,5);
//	OLED_ShowNum(OLED1,0,7,TIM1->CCR2,5);
	OLED_ShowSignedNum(OLED1,0,3,(int16_t)T,5);
	OLED_ShowSignedNum(OLED1,1,3,(int16_t)P,5);
	OLED_ShowSignedNum(OLED1,2,3,(int16_t)L,5);
	OLED_ShowSignedNum(OLED1,3,3,(int16_t)R,5);
	OLED_Refresh(OLED1);
//	vTaskDelay(pdMS_TO_TICKS(20));
}

void Page4_Exit(void){
	OLED_Clear(OLED1);
}


void Page_Init_t(void){
	if(	!Manager_Init(&PageManager) ) {while(1){__NOP();}}
	if(	!Module_Init(&Page1,Page1_Init,Page1_Refresh,Page1_Exit) ) {while(1){__NOP();}}
	if(	!Module_Register(&PageManager,&Page1) ) {while(1){__NOP();}}
	if(	!Module_Init(&Page2,Page2_Init,Page2_Refresh,Page2_Exit) ) {while(1){__NOP();}}
	if(	!Module_Register(&PageManager,&Page2) ) {while(1){__NOP();}}
	if(	!Module_Init(&Page3,Page3_Init,Page3_Refresh,Page3_Exit) ) {while(1){__NOP();}}
	if(	!Module_Register(&PageManager,&Page3) ) {while(1){__NOP();}}
	if(	!Module_Init(&Page4,Page4_Init,Page4_Refresh,Page4_Exit) ) {while(1){__NOP();}}
	if(	!Module_Register(&PageManager,&Page4) ) {while(1){__NOP();}}
}







