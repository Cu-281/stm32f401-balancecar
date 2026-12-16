#include "motor_cl_parameter.h"
const Motor_cl_Param MotorParamL = {
	.enc_cnt_per_rev = 900,   /* 编码器每圈计数，CNT/r        */
    .max_motor_speed = 4300,   	/* 满占空比转速，   CNT/s       */
    .max_out_speed = 4000,     	/* 业务输出限幅，   CNT/s       */
	.spdcmdlimit = 1000,		/*速度指令区间（默认对称）*/
	.posdeadnum = 1,//在位置环附近多少cnt处关闭位置环输出（恒0，开启位置闭环时有效），可理解为允许的误差
	.T = 1,									//调用周期，单位ms
	.mode = MOTOR_CL_ONLYSPD
};

const Motor_cl_Param MotorParamR = {
	.enc_cnt_per_rev = 900,   /* 编码器每圈计数，CNT/r        */
    .max_motor_speed = 4300,   	/* 满占空比转速，   CNT/s       */
    .max_out_speed = 4000,     	/* 业务输出限幅，   CNT/s       */
	.spdcmdlimit = 1000,		/*速度指令区间（默认对称）*/
	.posdeadnum = 1,//在位置环附近多少cnt处关闭位置环输出（恒0，开启位置闭环时有效），可理解为允许的误差
	.T = 1,									//调用周期，单位ms
	.mode = MOTOR_CL_ONLYSPD
};