#ifndef __PAGEMANAG_H
#define __PAGEMANAG_H
#include "Works.h"
#include "OLED.h"
extern OLED_Driver* OLED1;
extern Manager_TypeDef PageManager;

void Page_Init_t(void);

static inline void PageRefresh(void){
	Module_Process(&PageManager);
}


#endif
