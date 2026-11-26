#ifndef __EXTI_MANAGER_H
#define __EXTI_MANAGER_H
#include "User_Pin_Map.h"
typedef void (*EXTI_callback)(uint16_t dependingmask);

typedef struct {
	HW_TYPES hwtype;
	SH_GPIO_Port* port;
	EXTI_callback callback;
	bool occupied;
} EXTI_Line;

extern EXTI_Line EXTI_list[16];

static inline uint8_t EXTI_Line_to_Index(uint32_t Line)
{
	if ((Line & (Line - 1)) != 0) return 0xFF; 
	return __builtin_ctz(Line);
}

static inline EXTI_Line* Get_EXTI(uint32_t Line)
{
	if(!IS_GET_EXTI_LINE(Line)){return NULL;}
	if(EXTI_Line_to_Index(Line) > 15){return NULL;}
	return &EXTI_list[EXTI_Line_to_Index(Line)];
}

static inline bool Is_EXTI_Line_Free(uint32_t Line)
{
	if(!IS_GET_EXTI_LINE(Line)){return true;}
	if(EXTI_Line_to_Index(Line) > 15){return true;}
	return !Get_EXTI(Line)->occupied;
}

static inline bool EXTI_Line_Register(uint32_t Line,HW_TYPES type,SH_GPIO_Port* port,EXTI_callback callback)
{
	if(!Is_EXTI_Line_Free(Line)){return false;}
	uint8_t idx = EXTI_Line_to_Index(Line);
	EXTI_list[idx].callback = callback;
	EXTI_list[idx].hwtype = type;
	EXTI_list[idx].port = port;
	EXTI_list[idx].occupied = true;
	return true;
}
static inline void EXTI_IRQHandler(uint32_t group_mask)
{
    uint32_t pending = EXTI->PR & group_mask;   // 只关心本组使能的线
    while (pending) {
        uint8_t line = __builtin_ctz(pending);  // 取最低位线号
        pending &= (pending - 1);               // 清除该位

        // 清除硬件中断标志（写1清除）
        EXTI->PR = (1 << line);

        // 有效性检查（与原始代码一致，无效则死锁）
        if (line >= 16 || !EXTI_list[line].occupied || EXTI_list[line].callback == NULL) {
            __disable_irq();
            while (1) { __NOP(); }
        }

        // 调用注册的回调，传入的 dependingmask 可由回调自行解析
        EXTI_list[line].callback(1 << line);
    }
}
#endif
