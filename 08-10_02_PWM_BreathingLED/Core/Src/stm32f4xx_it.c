/**
  ******************************************************************************
  * @file    stm32f4xx_it.c
  * @brief   中断服务函数
  ******************************************************************************
  *
  * 本实验只用到两个中断，两个都遵循同一条原则：**中断里只记账，不做活**。
  *
  *   EXTI0_IRQHandler      —— K1 按下瞬间触发（下降沿）
  *   TIM6_DAC_IRQHandler   —— TIM6 溢出，1 ms 一次
  *
  * 注意 TIM6 和 DAC 共用同一个中断向量（STM32F4 的固定设计），
  * 本工程没有开 DAC，所以直接当作 TIM6 的中断处理即可。
  */
#include "main.h"
#include "stm32f4xx_it.h"
#include "app.h"

/* ---------------- Cortex-M4 处理器异常 ---------------- */

void NMI_Handler(void)
{
    while (1)
    {
    }
}

void HardFault_Handler(void)
{
    while (1)
    {
    }
}

void MemManage_Handler(void)
{
    while (1)
    {
    }
}

void BusFault_Handler(void)
{
    while (1)
    {
    }
}

void UsageFault_Handler(void)
{
    while (1)
    {
    }
}

void SVC_Handler(void)
{
}

void DebugMon_Handler(void)
{
}

void PendSV_Handler(void)
{
}

void SysTick_Handler(void)
{
    /* HAL 的毫秒计数，HAL_Delay/HAL_GetTick 靠它 */
    HAL_IncTick();
}

/* ---------------- 外部中断：K1 ---------------- */

void EXTI0_IRQHandler(void)
{
    /* HAL 会调用 HAL_GPIO_EXTI_Callback，清标志位也在这一层里完成 */
    HAL_GPIO_EXTI_IRQHandler(KEY1_Pin);
}

/**
  * @brief  引脚中断回调：只置候选事件，不做消抖
  * @note   如果在这里写 HAL_Delay(20)，按住按键期间所有同级以下中断都会被堵住，
  *         TIM6 的 1 ms 节拍会因此停摆，呼吸灯直接卡死。
  */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == KEY1_Pin)
    {
        App_OnExti();
    }
}

/* ---------------- 定时器中断：TIM6 1 ms 节拍 ---------------- */

void TIM6_DAC_IRQHandler(void)
{
    HAL_TIM_IRQHandler(&htim6);
}

/**
  * @brief  TIM6 周期溢出回调：只累加时间
  * @note   呼吸灯的亮度计算放在主循环，这里绝不能做除法或写寄存器，
  *         否则 1 ms 中断会越拖越长，节拍就不准了。
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM6)
    {
        App_OnTickIsr();
    }
}