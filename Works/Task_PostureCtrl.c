#include "Works.h"
#include "ControlLink.h"
//姿态环参数用变量定义，方便未来加本地或远程调参
float xAnglePID_P = 0.5f;
float xAnglePID_I = 0.01f;
float xAnglePID_D = 0.05f;
float xAnglePID_OL = 4000;
float xAnglePID_IL = 1000;
float xAngleSpdPID_P = 10.0f;
float xAngleSpdPID_I = 1.0f;
float xAngleSpdPID_D = 1.5f;
float xAngleSpdPID_OL = 4000;
float xAngleSpdPID_IL = 4000;

static TickType_t xLastWakeTime;

static CtrlNode_TypeDef xAngle;
static CtrlNode_TypeDef xAngleSpd;
static CtrlLink_TypeDef PostCtrlLink;
static uint8_t PostCtrlLink_Divs[2] = {5,1};

static PID_typedef xAnglePID; 
static PID_typedef xAngleSpdPID; 

QMI8658_RawData IMUdata = {0};
ctrl_data_t xAngleIN[2] = {585,0};//{目标，现在}
ctrl_data_t xAngleOut[3] = {0};		//{目标角速度，passzero，unstable}
ctrl_data_t xAngleSpdIN[4] = {0};//{目标，现在，passzero，unstable}
ctrl_data_t xAngleSpdOut = 0;

void xAnglelaw(void* arg,ctrl_data_t* data, ctrl_data_t* out){
	static int lerr = 0;
	static int64_t err = 0;
	static int16_t k = 0;
	static float m = 0.99;
	err = data[0] - data[1];
	out[1] = err * lerr < 0 ? 0 : 3;
	if(err * lerr > 0 && (err > 0 ? err : -err) > 2){
		k += 1;
//		if(k > 1000){xAngleIN[0] += err < 0 ? -(k/80) : (k/80);}
	}else{
		k -= 3;
		
	}
	k = k > 0 ? k : -k;
	if(k > 20){out[2] = err > 0 ? 1 : -1;}
	

	lerr = err;
	if(err < 100){m = 0.5;}
	xAnglePID.intergal = m * xAnglePID.intergal;
	
	out[0] =  pid_use(data[0],data[1],&xAnglePID);
//	if(err > 0 ? err : -err < 5){out[0] = 0;}
}
void xAngleout(void* arg,ctrl_data_t* data){
	CtrlNode_TypeDef* next = (CtrlNode_TypeDef*)arg;
	next->data[0] = data[0];
	next->data[2] = data[1];
}
void xAngleSpdlaw(void* arg,ctrl_data_t* data, ctrl_data_t* out){
	static int64_t err = 0;
	static float m = 0.99;
	static uint8_t passzero = 0;
	
	passzero = data[1];
	err = data[0] - data[1];
	if(err < 30){m = 0.5;}
	uint16_t abs = data[0] > 0 ? data[0] : -data[0];
	xAngleSpdPID.intergal = m * xAngleSpdPID.intergal;
	int16_t pidout = pid_use_incremental(data[0],data[1],&xAngleSpdPID);
//	float pidk = pidout * data[0] < 0 ? 0.5f : 0.01f;
//	float targetl = 2.0f - pidk;
	float k = 2.5f;
	float pidk = 1.0f;
	if(abs < 30){pidk = 2.5f;}
//	if(abs > 300 && pidout * data[0] > 0){
//		k = 5.0;
//		pidk = 0;
//	}
	float targetl = k - pidk;
	*out = pidk * pidout + targetl * data[0];
	if(!passzero--){*out -= data[1] * 10;}
	if(data[3] != 0){*out += 4000 * data[3];}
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
                 xAngleOut,
                 3,
                 xAnglelaw,
                 xAngleout);
	CtrlNodeInit(Queue_PostCmdToMotor,
				 &xAngleSpd,
                 xAngleSpdIN,
                 4,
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
		xAngleSpdIN[1] = abs > 3 ? IMUdata.gx : 0;
		CtrlLink_Update(&PostCtrlLink);
		xQueueOverwrite(Queue_PostTargetToDisplay,&(xAngleIN[0]));
		vTaskDelayUntil(&xLastWakeTime,pdMS_TO_TICKS(1));
	}
}
