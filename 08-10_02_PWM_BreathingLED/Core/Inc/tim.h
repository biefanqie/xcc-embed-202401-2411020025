/**
  ******************************************************************************
  * @file    tim.h
  * @brief   TIM6（1 ms 应用节拍）与 TIM10（LED 的 PWM 输出）声明
  ******************************************************************************
  *
  * 这两个定时器在本实验里是两种完全不同的角色：
  *   TIM6  —— 只用来数时间。溢出中断里只置一个"时间到了"的标志位，
  *            真正的判断和动作全部放回主循环，避免在中断里做复杂逻辑。
  *   TIM10 —— 只用来出波形。CH1 输出 PWM，改 CCR1 就改亮度，全程不产生中断。
  */
#ifndef __TIM_H
#define __TIM_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

void MX_TIM6_Init(void);
void MX_TIM10_Init(void);

/* 把占空比按 tick 写进 TIM10 的 CCR1（0 ~ PWM_PERIOD_TICKS-1） */
void PWM_SetCompare(uint32_t ticks);

#ifdef __cplusplus
}
#endif

#endif /* __TIM_H */