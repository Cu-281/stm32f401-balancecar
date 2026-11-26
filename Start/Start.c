#include "Start.h"
void SystemClock_Config_HSI(void)
{
    // 1. 复位 RCC 时钟配置到默认值
    RCC_DeInit();

    // 2. 使能内部高速时钟 HSI (默认就是开的，但保险起见)
    RCC_HSICmd(ENABLE);
    while (RCC_GetFlagStatus(RCC_FLAG_HSIRDY) == RESET);

    // 3. 配置 PLL 时钟源为 HSI (16MHz)
    //    公式: PLL_VCO = (HSI / PLL_M) * PLL_N
    //          SYSCLK = PLL_VCO / PLL_P
    //    计算: (16MHz / 16) * 336 = 336MHz
    //          SYSCLK = 336MHz / 2 = 168MHz
    RCC_PLLConfig(RCC_PLLSource_HSI,    // 关键改动：使用 HSI
                  16,                   // PLL_M = 16 (16MHz/16=1MHz)
                  336,                  // PLL_N = 336
                  2,                    // PLL_P = 2 (输出 168MHz)
                  7);                   // PLL_Q = 7

    // 4. 使能 PLL
    RCC_PLLCmd(ENABLE);
    while (RCC_GetFlagStatus(RCC_FLAG_PLLRDY) == RESET);

    // 5. 配置 Flash 预取指、缓存和等待周期 (168MHz 需要 5 个等待周期)
    FLASH->ACR = FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN | FLASH_ACR_LATENCY_5WS;

    // 6. 配置 AHB/APB 分频
    RCC_HCLKConfig(RCC_SYSCLK_Div1);   // HCLK = 168MHz
    RCC_PCLK1Config(RCC_HCLK_Div4);    // APB1 = 42MHz (最大 42MHz)
    RCC_PCLK2Config(RCC_HCLK_Div2);    // APB2 = 84MHz (最大 84MHz)

    // 7. 切换系统时钟为 PLL
    RCC_SYSCLKConfig(RCC_SYSCLKSource_PLLCLK);

    // 8. 等待切换完成
    while (RCC_GetSYSCLKSource() != 0x08); // 0x08 表示 PLL 已作为系统时钟

    // 9. 更新系统核心时钟变量（供延时函数等使用）
    SystemCoreClockUpdate();
}