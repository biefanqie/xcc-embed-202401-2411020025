/**
  ******************************************************************************
  * @file    stm32f4xx_hal_msp.c
  * @brief   MCU 支持包：底层时钟与引脚复用
  ******************************************************************************
  *
  * 这里做两件 HAL 不会自动替你做的事：
  *   1. 打开外设所在的 APB 总线时钟
  *   2. 把引脚复用到对应的复用功能编号（AF）
  * 少做第 2 步，定时器照样在跑，但引脚上不会有波形 —— 这是新手最常见的"灯不亮"。
  */
#include "main.h"

void HAL_MspInit(void)
{
    __HAL_RCC_SYSCFG_CLK_ENABLE();
    __HAL_RCC_PWR_CLK_ENABLE();
    HAL_NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);
}

/* ---------------- TIM6：1 ms 节拍 ---------------- */

void HAL_TIM_Base_MspInit(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM6)
    {
        __HAL_RCC_TIM6_CLK_ENABLE();

        /* 节拍中断优先级最低，可被按键中断打断 */
        HAL_NVIC_SetPriority(TIM6_DAC_IRQn, 3, 0);
        HAL_NVIC_EnableIRQ(TIM6_DAC_IRQn);
    }
}

void HAL_TIM_Base_MspDeInit(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM6)
    {
        __HAL_RCC_TIM6_CLK_DISABLE();
        HAL_NVIC_DisableIRQ(TIM6_DAC_IRQn);
    }
}

/* ---------------- TIM10：PWM 输出 ---------------- */

void HAL_TIM_PWM_MspInit(TIM_HandleTypeDef *htim)
{
    GPIO_InitTypeDef init = {0};

    if (htim->Instance == TIM10)
    {
        __HAL_RCC_TIM10_CLK_ENABLE();
        __HAL_RCC_GPIOF_CLK_ENABLE();

        /* PF6 -> TIM10_CH1，复用功能 AF3。
         * 注意这里是关键一步：PF6 在 gpio.c 里先当普通输出把灯关掉，
         * 一旦复用到 AF3，引脚电平就完全由 TIM10 的 CH1 接管了。 */
        init.Pin       = LED_Pin;
        init.Mode      = GPIO_MODE_AF_PP;
        init.Pull      = GPIO_NOPULL;
        init.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
        init.Alternate = GPIO_AF3_TIM10;
        HAL_GPIO_Init(LED_GPIO_Port, &init);

        /* PWM 靠硬件出波形，不需要任何中断 */
    }
}

void HAL_TIM_PWM_MspDeInit(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM10)
    {
        __HAL_RCC_TIM10_CLK_DISABLE();
        HAL_GPIO_DeInit(LED_GPIO_Port, LED_Pin);
    }
}