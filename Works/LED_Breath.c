#include "Works.h"
void LED_HW_Init(void)
{
	SH_Enable_Clock_GPIO(GPIOA);
	SH_Enable_Clock_GPIO(GPIOC);
	SH_Enable_Clock_TIM(TIM3);
	
	
	GPIO_InitTypeDef GPIO_InitStruct;
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF;
	GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_6;
	GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
	
	GPIO_Init(GPIOA,&GPIO_InitStruct);
	
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource6,GPIO_AF_TIM3);
	
	TIM_TimeBaseInitTypeDef TimeBase;
	TimeBase.TIM_ClockDivision = TIM_CKD_DIV1;
	TimeBase.TIM_CounterMode = TIM_CounterMode_Up;
	TimeBase.TIM_Period = 999;
	TimeBase.TIM_Prescaler = 84 - 1;
	TimeBase.TIM_RepetitionCounter = 0;
	
	TIM_TimeBaseInit(TIM3,&TimeBase);
	
	TIM_OCInitTypeDef OC;
    OC.TIM_OCMode = TIM_OCMode_PWM1;           // PWM模式1（向上计数时，CCR<CNT时输出有效）
    OC.TIM_OutputState = TIM_OutputState_Enable;
    OC.TIM_OutputNState = TIM_OutputNState_Disable; // 互补通道不用
    OC.TIM_Pulse = 0;                          // 初始占空比 = 0
    OC.TIM_OCPolarity = TIM_OCPolarity_High;   // 有效电平为高
    OC.TIM_OCNPolarity = TIM_OCNPolarity_High; // 无用
    OC.TIM_OCIdleState = TIM_OCIdleState_Reset;
    OC.TIM_OCNIdleState = TIM_OCNIdleState_Reset;
    TIM_OC1Init(TIM3, &OC);
	
	TIM_OC1PreloadConfig(TIM3,TIM_OCPreload_Enable);
    // 5. 使能TIM1及主输出
	
    SH_TIM_Enable(TIM3);
    //TIM_CtrlPWMOutputs(TIM3, ENABLE);          // 高级定时器必须使能MOE位
	
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_OUT;
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_13;
	GPIO_Init(GPIOC,&GPIO_InitStruct);
	SH_GPIO_SetPins(GPIOC,GPIO_Pin_13);
}

void LED_light_Fuc(void* pvParameters)
{
    uint16_t brightness = 0;
    uint16_t step = 20;                      // 每次变化的步长，调整呼吸速度
    int8_t direction = 1;                     // 方向：1增加，-1减小
    uint16_t period = TIM3->ARR + 1;           // 获取周期值（168000）

    while (1)
    {
        // 更新亮度值，实现渐变
        
        if(brightness >= 900){
			SH_GPIO_TogglePins(GPIOC,GPIO_Pin_13);
			direction = -1;
		}else if(brightness <= 100){
			SH_GPIO_TogglePins(GPIOC,GPIO_Pin_13);
			direction = 1;
		}
		brightness += step * direction;
		
		// 设置当前占空比（限制在0~period-1）
        SH_TIM_SetCompare(TIM3,1 ,brightness);    // 或直接 TIM1->CCR1 = brightness;
		
        vTaskDelay(pdMS_TO_TICKS(20));         // 每20ms更新一次，不影响系统实时性
    }
}