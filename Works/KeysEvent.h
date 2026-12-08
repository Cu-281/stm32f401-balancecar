#ifndef __KEYS_EVENT_H
#define __KEYS_EVENT_H
#include "key.h"
#include "PageManage.h"
#include "Soft_WWDG.h"
#include "FreeRTOS.h"

void Key1_Callback(void);
//由于Key没有任务，不能自己初始化，需要主函数手动在开启任务前，硬件初始化后调用
void Keys_Config(void);


#endif
