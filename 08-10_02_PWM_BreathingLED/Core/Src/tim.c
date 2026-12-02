/**
  ******************************************************************************
  * @file    tim.c
  * @brief   TIM6（1 ms 节拍）与 TIM10（PWM 输出）的实现
  ******************************************************************************
  *
  * 时钟换算（本工程 168 MHz 主频，APB1 4 分频 = 42 MHz，APB2 2 分频 = 84 MHz）：
  *
  *   TIM6 挂 APB1。APB1 的分频系数不是 1，定时器时钟要再乘 2：
  *       定时器时钟 84 MHz / (84) = 1 MHz，1 tick = 1 us
  *       Period = 1000 -> 每 1000 tick 溢出一次 -> 1 ms 一次
  *       节拍频率 = 1 MHz / 1000 = 1 kHz
  *
  *   TIM10 挂 APB2，同样乘 2：
  *       定时器时钟 168 MHz / (84) = 2 MHz，1 tick = 0.5 us
  *       Period = 2000 -> PWM 频率 = 2 MHz / 2000 = 1 kHz，周期 1 ms
  *       CCR1 = k 时，低电平（亮）持续 k 个 tick = k × 0.5 us
  *       占空比 = CCR1 / 2000 × 100%
  */
#include "tim.h"

TIM_HandleTypeDef htim6;
TIM_HandleTypeDef htim10;

/* -------------------------------------------------------------------------- */
/* TIM6：1 ms 应用节拍                                                        */
/* -------------------------------------------------------------------------- */
void MX_TIM6_Init(void)
{
    TIM_MasterConfigTypeDef master = {0};

    htim6.Instance               = TIM6;
    htim6.Init.Prescaler         = 84U - 1U;     /* 84 MHz -> 1 MHz */
    htim6.Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim6.Init.Period            = 1000U - 1U;   /* 1 MHz / 1000 = 1 kHz */
    htim6.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim6.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    if (HAL_TIM_Base_Init(&htim6) != HAL_OK)
    {
        Error_Handler();
    }

    /* 本实验没有别的外设需要被 TIM6 触发，TRGO 保持复位值即可 */
    master.MasterOutputTrigger = TIM_TRGO_RESET;
    master.MasterSlaveMode     = TIM_MASTERSLAVEMODE_DISABLE;
    if (HAL_TIMEx_MasterConfigSynchronization(&htim6, &master) != HAL_OK)
    {
        Error_Handler();
    }
}

/* -------------------------------------------------------------------------- */
/* TIM10：CH1 输出 PWM 到 PF6 驱动 L7                                          */
/* -------------------------------------------------------------------------- */
void MX_TIM10_Init(void)
{
    TIM_OC_InitTypeDef oc = {0};

    htim10.Instance               = TIM10;
    htim10.Init.Prescaler         = PWM_PRESCALER - 1U;      /* 168 MHz -> 2 MHz */
    htim10.Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim10.Init.Period            = PWM_PERIOD_TICKS - 1U;   /* 2 MHz / 2000 = 1 kHz */
    htim10.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim10.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    if (HAL_TIM_PWM_Init(&htim10) != HAL_OK)
    {
        Error_Handler();
    }

    /* PWM 模式 1：计数值小于 CCR1 时输出"有效电平"。
     * L7 低电平点亮，所以把有效电平设成 LOW：
     *   CCR1 越大 -> 低电平持续越久 -> 灯越亮；CCR1=0 时全灭。
     *   注意不能反过来用极性 HIGH 再翻转 CCR，那样占空比的物理含义会乱。 */
    oc.OCMode       = TIM_OCMODE_PWM1;
    oc.Pulse        = 0U;                    /* 上电先 0% */
    oc.OCPolarity   = TIM_OCPOLARITY_LOW;
    oc.OCNPolarity  = TIM_OCNPOLARITY_HIGH;
    oc.OCFastMode   = TIM_OCFAST_DISABLE;
    oc.OCIdleState  = TIM_OCIDLESTATE_RESET;
    oc.OCNIdleState = TIM_OCNIDLESTATE_RESET;
    if (HAL_TIM_PWM_ConfigChannel(&htim10, &oc, TIM_CHANNEL_1) != HAL_OK)
    {
        Error_Handler();
    }
}

/**
  * @brief  写占空比
  * @param  ticks  0 ~ PWM_PERIOD_TICKS-1
  *                0 表示常灭；PWM_FULL_TICKS 表示常亮
  */
void PWM_SetCompare(uint32_t ticks)
{
    if (ticks > PWM_PERIOD_TICKS - 1U)
    {
        ticks = PWM_PERIOD_TICKS - 1U;
    }
    __HAL_TIM_SET_COMPARE(&htim10, TIM_CHANNEL_1, ticks);
}