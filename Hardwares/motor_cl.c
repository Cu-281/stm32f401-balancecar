#include "motor_cl.h"

struct Motor_cl_TypeDef{
	int64_t cnt;
	int16_t lastcntgeted;
	int64_t lastcnt;
	int64_t targetcnt;							//位置环启用时有效
	int16_t targetspeed;						
	encoder_cntget cntget;
	motorcontrol_callback basespeedsetcallback;
	CtrlLink_TypeDef ctrllink;					//封装的控制链条实例
//	speedcrl speedcrl;/*速度环控制器*/
//	poscrl poscrl;/*位置环控制器，不需要可以用NULL*/
//	uint8_t dev;//分频，也就是执行多少次速度环才执行一次位置环
//	uint8_t posdeadnum;//在位置环附近多少cnt处关闭位置环输出（恒0，开启位置闭环时有效），可理解为允许的误差
};

