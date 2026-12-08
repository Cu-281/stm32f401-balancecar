#include "KeysEvent.h"
Key_Handle Key1,Key2;
extern SoftWWDG_Handle* Key1Delay;
extern SoftWWDG_Handle* Key2Delay;
void Key1_Callback(void){
//	Module_SetNext(&PageManager);
	SoftWWDG_Feed(Key1Delay);
	SoftWWDG_Enable(Key1Delay);
}

void Key2_Callback(void){
//	Module_SetNext(&PageManager);
	SoftWWDG_Feed(Key2Delay);
	SoftWWDG_Enable(Key2Delay);
}

void Keys_Config(void){
	Key1.port = KEY1_PORT;
	Key1.pinmask = KEY1_PIN;
	Key1.callback_fac = Key1_Callback;
	if(!Key_Init(&Key1,Key1_Callback,true)){while(1){__NOP();}}
	Key2.port = KEY2_PORT;
	Key2.pinmask = KEY2_PIN;
	Key2.callback_fac = Key2_Callback;
	if(!Key_Init(&Key2,Key2_Callback,true)){while(1){__NOP();}}
}