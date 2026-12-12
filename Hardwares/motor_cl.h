#ifndef __MOTOR_CL_H
#define __MOTOR_CL_H
#include "motor.h"
#include "pid.h"
#include "ControlLink.h"
#include "motor_cl_parameter.h"

typedef int16_t (*speedcrl)(void);	

typedef int16_t (*poscrl)(void);	

typedef int16_t (*encoder_cntget)(void);

typedef void (*motorcontrol_callback)(int16_t speed);

typedef struct Motor_cl_TypeDef Motor_cl_Handle;

typedef struct {
    uint16_t enc_cnt_per_rev;   /* 编码器每圈计数，CNT/r        */
    int16_t max_motor_speed;   	/* 满占空比转速，   CNT/s       */
    int16_t max_out_speed;     	/* 业务输出限幅，   CNT/s       */
} Motor_cl_Param;


Motor_cl_Handle* Motor_cl_Init(encoder_cntget cntget,
								motorcontrol_callback basespeedsetcallback,
								speedcrl speedcrl,/*速度环控制器*/
								poscrl poscrl,/*位置环控制器，不需要可以用NULL*/
								uint8_t dev,//分频，也就是执行多少次速度环才执行一次位置环
								uint8_t posdeadnum//在位置环附近多少cnt处关闭位置环输出（恒0，开启位置闭环时有效），可理解为允许的误差
							);
void Motor_cl_Update(Motor_cl_Handle* M);

void Motor_cl_TargetSet(Motor_cl_Handle* M);

void Motor_cl_Update(Motor_cl_Handle* M);

#endif
