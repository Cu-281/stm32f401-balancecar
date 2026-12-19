#include "Works.h"
#include "ControlLink.h"
//姿态环参数用变量定义，方便未来加本地或远程调参
float xAnglePID_P = 0.1f;
float xAnglePID_I = 0.0f;
float xAnglePID_D = 0.01f;
float xAnglePID_OL = 500;
float xAnglePID_IL = 500;
float xAngleSpdPID_P = 0.1f;
float xAngleSpdPID_I = 0.0f;
float xAngleSpdPID_D = 0.01f;
float xAngleSpdPID_OL = 500;
float xAngleSpdPID_IL = 500;

static TickType_t xLastWakeTime;

static CtrlNode_TypeDef xAngle;
static CtrlNode_TypeDef xAngleSpd;
static CtrlLink_TypeDef PostCtrlLink;
static uint8_t PostCtrlLink_Divs[2] = {5,1};

static PID_typedef xAnglePID; 
static PID_typedef xAngleSpdPID; 

QMI8658_RawData IMUdata = {0};
ctrl_data_t xAngleIN[2] = {0};//{目标，现在}
ctrl_data_t xAngleOut = 0;
ctrl_data_t xAngleSpdIN[2] = {0};//{目标，现在}
ctrl_data_t xAngleSpdOut = 0;

void xAnglelaw(void* arg,ctrl_data_t* data, ctrl_data_t* out){
	*out =  pid_use(data[0],data[1],&xAnglePID);
}
void xAngleout(void* arg,ctrl_data_t* data){
	CtrlNode_TypeDef* next = (CtrlNode_TypeDef*)arg;
	next->data[0] = *data;
}
void xAngleSpdlaw(void* arg,ctrl_data_t* data, ctrl_data_t* out){
	*out = pid_use(data[0],data[1],&xAngleSpdPID);
}
void xAngleSpdout(void* arg,ctrl_data_t* data){
	QueueHandle_t Q = (QueueHandle_t)arg;
	xQueueOverwrite(Q,data);
	xQueueOverwrite(Queue_PostCmdToDisplay,data);
}

void Task_PostureCtrl_Fuc(void* pvParameters){

	pid_init_float(&xAnglePID,xAnglePID_P,xAnglePID_I,xAnglePID_D,xAnglePID_OL,xAnglePID_IL,10);
	pid_init_float(&xAngleSpdPID,xAngleSpdPID_P,xAngleSpdPID_I,xAngleSpdPID_D,xAngleSpdPID_OL,xAngleSpdPID_IL,10);
	
	CtrlNodeInit(&xAngleSpd,
				 &xAngle,
                 xAngleIN,
                 2,
                 &xAngleOut,
                 1,
                 xAnglelaw,
                 xAngleout);
	CtrlNodeInit(Queue_PostCmdToMotor,
				 &xAngleSpd,
                 xAngleSpdIN,
                 2,
                 &xAngleSpdOut,
                 1,
                 xAngleSpdlaw,
                 xAngleSpdout);
	CtrlNode_TypeDef Nodes[2] = {xAngle,xAngleSpd};
	PostCtrlLink.Nodes = Nodes;
	PostCtrlLink.NodeNum = 2;
	CtrlLink_Init(&PostCtrlLink,2,PostCtrlLink_Divs);
	
	
	xLastWakeTime = xTaskGetTickCount();
	while(1){
		xQueueReceive(Queue_IMUDataToPostCtrl,&IMUdata,0);
		xAngleIN[1] = IMUdata.ay;
		uint16_t abs = IMUdata.gx > 0 ? IMUdata.gx : -IMUdata.gx;
		xAngleSpdIN[1] = abs > 300 ? IMUdata.gx : 0;
		CtrlLink_Update(&PostCtrlLink);
		vTaskDelayUntil(&xLastWakeTime,pdMS_TO_TICKS(1));
	}
}
