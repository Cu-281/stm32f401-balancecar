#include "Works.h"
#include "motor_cl.h"
#include "motor_cl_parameter.h"

#define PID_KP_POSL		1.0f
#define PID_KI_POSL		0.0f
#define PID_KD_POSL		0.0f
#define PID_LIMITI_POSL	40000
#define PID_LIMITO_POSL	40000

#define PID_KP_SPDL	0.4f
#define PID_KI_SPDL	0.01f
#define PID_KD_SPDL	0.1f
#define PID_LIMITI_SPDL	4000
#define PID_LIMITO_SPDL	4000

#define PID_KP_POSR		1.0f
#define PID_KI_POSR		0.0f
#define PID_KD_POSR		0.0f
#define PID_LIMITI_POSR	40000
#define PID_LIMITO_POSR	40000

#define PID_KP_SPDR	0.4f
#define PID_KI_SPDR	0.01f
#define PID_KD_SPDR	0.1f
#define PID_LIMITI_SPDR	4000
#define PID_LIMITO_SPDR	4000

static Motor_Config_TypeDef M_Config;
static Motor_cl_Handle* M_cler_L;
static Motor_cl_Handle* M_cler_R;
static Motor_Handle* ML;
static Motor_Handle* MR;

static PID_typedef L_PID_POS;
static PID_typedef L_PID_SPD;
static PID_typedef R_PID_POS;
static PID_typedef R_PID_SPD;

static uint16_t basespdcmd = 0;
static uint16_t diffspdcmd = 0;

static TickType_t xLastWakeTime;

static inline int32_t cntgetL(void){return ENCODER1_TIMx->CNT;}
static inline int32_t cntgetR(void){return ENCODER2_TIMx->CNT;}

static inline int64_t posctrl_L(int32_t now,int32_t target){
	return pid_use(target,now,&L_PID_POS);
}
static inline int64_t spdctrl_L(int32_t now,int32_t target){
	
	return pid_use(target,now,&L_PID_SPD);
}
static inline int64_t posctrl_R(int32_t now,int32_t target){
	return pid_use(target,now,&R_PID_POS);
}
static inline int64_t spdctrl_R(int32_t now,int32_t target){
	
	return pid_use(target,now,&R_PID_SPD);
}

static inline void speedset_L(int16_t spd){
	xQueueOverwrite(Queue_LMotorCmdToDisplay,&spd);
	Motor_SpeedSet(ML,spd);
}
static inline void speedset_R(int16_t spd){
	xQueueOverwrite(Queue_RMotorCmdToDisplay,&spd);
	Motor_SpeedSet(MR,spd);
}

void Task_MotorControl_Fuc(void* pvParameters){
//	pid控制器初始化
	pid_init_float(&L_PID_POS,PID_KP_POSL,PID_KI_POSL,PID_KD_POSL,PID_LIMITI_POSL,PID_LIMITO_POSL,10);
	pid_init_float(&R_PID_POS,PID_KP_POSR,PID_KI_POSR,PID_KD_POSR,PID_LIMITI_POSR,PID_LIMITO_POSR,10);
	pid_init_float(&L_PID_SPD,PID_KP_SPDL,PID_KI_SPDL,PID_KD_SPDL,PID_LIMITI_SPDL,PID_LIMITO_SPDL,10);
	pid_init_float(&R_PID_SPD,PID_KP_SPDR,PID_KI_SPDR,PID_KD_SPDR,PID_LIMITI_SPDR,PID_LIMITO_SPDR,10);
	
//	电机定义初始化
	M_Config.IN1.Port = MOTOR1_IN1PORT;
	M_Config.IN1.Pinnum = MOTOR1_IN1;
	M_Config.IN2.Port = MOTOR1_IN2PORT;
	M_Config.IN2.Pinnum = MOTOR1_IN2;
	M_Config.TIMx = MOTOR1_TIMx;
	M_Config.TIM_Chanel = 1;
	ML = Motor_Config(&M_Config);
	
	M_Config.IN1.Port = MOTOR2_IN1PORT;
	M_Config.IN1.Pinnum = MOTOR2_IN1;
	M_Config.IN2.Port = MOTOR2_IN2PORT;
	M_Config.IN2.Pinnum = MOTOR2_IN2;
	M_Config.TIMx = MOTOR2_TIMx;
	M_Config.TIM_Chanel = 2;
	MR = Motor_Config(&M_Config);
	
//	电机闭环控制器
	M_cler_L = Motor_cl_Init(cntgetL,
								speedset_L,
								spdctrl_L,	/*速度环控制器*/
								posctrl_L,	/*位置环控制器，不需要可以用NULL*/
								5,			//分频，也就是执行多少次速度环才执行一次位置环
								MotorParamL
								);

	M_cler_R = Motor_cl_Init(cntgetR,
								speedset_R,
								spdctrl_R,	/*速度环控制器*/
								posctrl_R,	/*位置环控制器，不需要可以用NULL*/
								5,			//分频，也就是执行多少次速度环才执行一次位置环
								MotorParamR
								);
//	Motor_cl_TargetSpdSet(M_cler_L,500);
//	Motor_cl_TargetSpdSet(M_cler_R,500);
	//Motor_cl_TargetPosSet(M_cler_L,20000);
	vTaskDelay(pdMS_TO_TICKS(3000));
	xLastWakeTime = xTaskGetTickCount();
	while(1){
		xQueueReceive(Queue_PostCmdToMotor,&basespdcmd,0);
		int16_t spdl = basespdcmd - diffspdcmd;
		int16_t spdr = basespdcmd + diffspdcmd;
		Motor_cl_TargetSpdSet(M_cler_L,spdl);
		Motor_cl_TargetSpdSet(M_cler_R,spdr);
		Motor_cl_Update(M_cler_L);
		Motor_cl_Update(M_cler_R);
		xQueueOverwrite(Queue_LMotorCmdToDisplay,&spdl);
		xQueueOverwrite(Queue_RMotorCmdToDisplay,&spdr);
		vTaskDelayUntil(&xLastWakeTime,pdMS_TO_TICKS(1));
	}
}