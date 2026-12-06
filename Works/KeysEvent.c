#include "KeysEvent.h"
Key_Handle Key1;
void Key1_Callback(void){
	Module_SetNext(&PageManager);
}

void Keys_Config(void){
	Key1.port = KEY1_PORT;
	Key1.pinmask = KEY1_PIN;
	Key1.callback_fac = Key1_Callback;
	if(!Key_Init(&Key1,Key1_Callback,true)){while(1){__NOP();}}
}