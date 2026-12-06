#include "key.h"

// 核心：16个EXTI线，每个线固定对应一个按键句柄
static Key_Handle* g_exti_handlers[16] = {NULL};

// 使能状态掩码（维护本地副本，便于快速查询）
static uint16_t g_enabled_mask = 0;

bool Key_Init(Key_Handle* key,key_callback callback_fac, bool status)
{
	uint32_t pinmask = key->pinmask;
	SH_GPIO_Port* port = key->port;
    if (!key || !port || !pinmask) return false;

    // 1. 确保pinmask只有一个bit
    if (pinmask & (pinmask - 1)) return false;

    uint8_t pinnum = __builtin_ctz(pinmask);      // 0~15
    if (pinnum > 15) return false;

    /* ===== NEW: 引脚资源校验（防止与其他外设冲突） ===== */
    uint8_t portindex = Port_to_Index(port);
    if (portindex >= PORT_INDEX_MAX) return false;       // 无效端口

    // 检查引脚是否已被占用
    if (!is_Pin_Free(portindex, pinnum)) {
        return false;
    }
    // 尝试注册引脚（标记为 KEY 类型，索引为 pinnum）
    if (Pin_Register(port, pinnum, HW_TYPE_KEY, pinnum) != 0) {
        return false;
    }
    /* 注：若后续步骤失败，需释放此引脚，见下方失败处理 */

    // 2. 检查EXTI线是否已被按键占用（双重检查）
    if (g_exti_handlers[pinnum] != NULL) {
        Free_Pin(portindex, pinnum);   // 释放引脚资源
        return false;
    }

    // 3. 使能GPIO时钟
//    SH_Enable_Clock_GPIO(port);

//    // 4. 配置GPIO为输入，上拉
//    GPIO_InitTypeDef GPIO_InitStruct = {
//        .GPIO_Mode  = GPIO_Mode_IN,
//        .GPIO_OType = GPIO_OType_PP,    // 输入模式下无效
//        .GPIO_Pin   = pinmask,
//        .GPIO_PuPd  = GPIO_PuPd_UP,
//        .GPIO_Speed = GPIO_Speed_50MHz
//    };
//    GPIO_Init(port, &GPIO_InitStruct);

//    // 5. 使能SYSCFG时钟
//    RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);

//    // 6. 映射EXTI线到GPIO端口
//    uint8_t port_source = 0;
//    if      (port == GPIOA) port_source = EXTI_PortSourceGPIOA;
//    else if (port == GPIOB) port_source = EXTI_PortSourceGPIOB;
//    else if (port == GPIOC) port_source = EXTI_PortSourceGPIOC;
//    else if (port == GPIOD) port_source = EXTI_PortSourceGPIOD;
//    else if (port == GPIOE) port_source = EXTI_PortSourceGPIOE;
//    else if (port == GPIOF) port_source = EXTI_PortSourceGPIOF;
//    else if (port == GPIOG) port_source = EXTI_PortSourceGPIOG;
//    else if (port == GPIOH) port_source = EXTI_PortSourceGPIOH;
//    else if (port == GPIOI) port_source = EXTI_PortSourceGPIOI;
//    else {
//        Free_Pin(portindex, pinnum);   // 释放引脚
//        return false;
//    }
//    SYSCFG_EXTILineConfig(port_source, pinnum);

//    // 7. 配置EXTI触发边沿（默认禁用）
//    EXTI_InitTypeDef exti = {
//        .EXTI_Line    = pinmask,
//        .EXTI_Mode    = EXTI_Mode_Interrupt,
//        .EXTI_Trigger = EXTI_Trigger_Rising,
//        .EXTI_LineCmd = DISABLE
//    };
//    switch (mode) {
//        case EDGE_RISE:      exti.EXTI_Trigger = EXTI_Trigger_Rising; break;
//        case EDGE_FALL:      exti.EXTI_Trigger = EXTI_Trigger_Falling; break;
//        case EDGE_RISE_FALL: exti.EXTI_Trigger = EXTI_Trigger_Rising_Falling; break;
//        default:
//            Free_Pin(portindex, pinnum);
//            return false;
//    }
//    EXTI_Init(&exti);

//    // 8. 确定中断向量号
//    IRQn_Type irqn;
//    if      (pinnum == 0)  irqn = EXTI0_IRQn;
//    else if (pinnum == 1)  irqn = EXTI1_IRQn;
//    else if (pinnum == 2)  irqn = EXTI2_IRQn;
//    else if (pinnum == 3)  irqn = EXTI3_IRQn;
//    else if (pinnum == 4)  irqn = EXTI4_IRQn;
//    else if (pinnum <= 9)  irqn = EXTI9_5_IRQn;
//    else if (pinnum <= 15) irqn = EXTI15_10_IRQn;
//    else {
//        Free_Pin(portindex, pinnum);
//        return false;
//    }

//    // 9. 配置NVIC
//    NVIC_InitTypeDef nvic = {
//        .NVIC_IRQChannel                   = irqn,
//        .NVIC_IRQChannelPreemptionPriority = 2,
//        .NVIC_IRQChannelSubPriority        = 2,
//        .NVIC_IRQChannelCmd                = ENABLE
//    };
//    NVIC_Init(&nvic);

    // 10. 保存到结构体
    key->port        = port;
    key->pinmask     = pinmask;
    key->callback_fac = callback_fac;
	
    /* MODIFIED: 先注册到EXTI_list，成功后再保存到g_exti_handlers */
    if (!EXTI_Line_Register((uint32_t)pinmask, HW_TYPE_KEY, port, Key_INT_Handler)) {
        Free_Pin(portindex, pinnum);   // 释放引脚
        return false;
    }
    g_exti_handlers[pinnum] = key;

    // 11. 根据status使能/禁用中断
    if (status) Key_Enable(key);
    else        Key_Disable(key);

    return true;
}

void Key_Enable(Key_Handle* key)
{
    if (!key) return;
    uint8_t pinnum = __builtin_ctz(key->pinmask);
    g_enabled_mask |= (1 << pinnum);
    SH_GPIO_EnableInterrupt(key->port, key->pinmask);
}

void Key_Disable(Key_Handle* key)
{
    if (!key) return;
    uint8_t pinnum = __builtin_ctz(key->pinmask);
    g_enabled_mask &= ~(1 << pinnum);
    SH_GPIO_DisableInterrupt(key->port, key->pinmask);
}

/* ===== 中断分发函数（修改后） ===== */
void Key_INT_Handler(uint16_t dependingmask)
{
    /* MODIFIED: 直接处理传入掩码，加上全局使能过滤 */
    dependingmask &= g_enabled_mask;
    if (dependingmask == 0) return;

    while (dependingmask) {
        uint8_t line = __builtin_ctz(dependingmask);
        dependingmask &= (dependingmask - 1);   // 清除最低位

        Key_Handle* key = g_exti_handlers[line];
        if (key && key->callback_fac) {
            key->callback_fac();
        }
    }
}

