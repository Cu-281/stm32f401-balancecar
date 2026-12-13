#ifndef __MOTOR_CL_H
#define __MOTOR_CL_H
#include "motor.h"
#include "pid.h"
#include "ControlLink.h"
#include "motor_cl_parameter.h"

#ifndef MAX_MOTOR_CL_NUM
#define MAX_MOTOR_CL_NUM 2
#endif
#if MAX_MOTOR_CL_NUM < 0
#error "MAX_MOTOR_CL_NUM must must greater than 0!"
#endif

typedef int64_t (*speedcrl)(int32_t now,int32_t target);

typedef int64_t (*poscrl)(int32_t now,int32_t target);

typedef int32_t (*encoder_cntget)(void);

typedef void (*motorcontrol_callback)(int16_t speed);

typedef struct Motor_cl_TypeDef Motor_cl_Handle;

typedef enum{
	MOTOR_CL_ONLYSPD = 0,
	MOTOR_CL_ONLYPOS = 1,
	MOTOR_CL_FULLSERVO
} Motor_cl_Mode;

typedef struct {
    uint16_t enc_cnt_per_rev;   /* 编码器每圈计数，CNT/r        */
    uint16_t max_motor_speed;   	/* 满占空比转速，   CNT/s       */
    uint16_t max_out_speed;     	/* 业务输出限幅，   CNT/s       */
	uint16_t spdcmdlimit;		/*速度指令区间（默认对称）*/
	uint8_t posdeadnum;//在位置环附近多少cnt处关闭位置环输出（恒0，开启位置闭环时有效），可理解为允许的误差
	uint8_t T;									//调用周期，单位ms
	Motor_cl_Mode mode;
} Motor_cl_Param;


Motor_cl_Handle* Motor_cl_Init(encoder_cntget cntget,
								motorcontrol_callback basespeedsetcallback,
								speedcrl speedcrl,/*速度环控制器*/
								poscrl poscrl,/*位置环控制器，不需要可以用NULL*/
								uint8_t div,//分频，也就是执行多少次速度环才执行一次位置环
								Motor_cl_Param Param
								);

void Motor_cl_Update(Motor_cl_Handle* M);

void Motor_cl_TargetPosSet(Motor_cl_Handle* M,int32_t target);//直接设置目标位置，位置环控制器为NULL或为纯速度闭环模式时直接返回

void Motor_cl_TargetSpdSet(Motor_cl_Handle* M,int32_t target);//设置速度，位置闭环模式会被拦截

#endif
