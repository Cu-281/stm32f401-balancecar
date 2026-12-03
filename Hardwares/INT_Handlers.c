#include "key.h"           // 可保留，但本文件只需包含 EXTI_Manager.h
#include "EXTI_Manager.h"  // 确保函数声明可见
#include "I2C_Driver.h"


/* 单线中断向量 */
void EXTI0_IRQHandler(void)
{
    EXTI_IRQHandler(0x0001);   // 只关心线0
}

void EXTI1_IRQHandler(void)
{
    EXTI_IRQHandler(0x0002);   // 线1
}

void EXTI2_IRQHandler(void)
{
    EXTI_IRQHandler(0x0004);   // 线2
}

void EXTI3_IRQHandler(void)
{
    EXTI_IRQHandler(0x0008);   // 线3
}

void EXTI4_IRQHandler(void)
{
    EXTI_IRQHandler(0x0010);   // 线4
}

/* 5~9 共用向量 */
void EXTI9_5_IRQHandler(void)
{
    EXTI_IRQHandler(0x03E0);   // 掩码：位5~9 (0x0020 | 0x0040 | 0x0080 | 0x0100 | 0x0200)
}

/* 10~15 共用向量 */
void EXTI15_10_IRQHandler(void)
{
    EXTI_IRQHandler(0xFC00);   // 掩码：位10~15 (0x0400 | 0x0800 | 0x1000 | 0x2000 | 0x4000 | 0x8000)
}

extern I2C_DriverHandle* I2C_Driver1;
void I2C1_EV_IRQHandler(void)
{
	I2C_PushStep(I2C_Driver1);
}

void I2C1_ER_IRQHandler(void)
{
	I2C_PushStep(I2C_Driver1);
}



