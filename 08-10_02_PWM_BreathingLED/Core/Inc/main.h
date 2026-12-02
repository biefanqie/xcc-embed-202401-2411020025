/**
  ******************************************************************************
  * @file    main.h
  * @brief   实验3：PWM 调光与按键控制呼吸灯 —— 公共声明
  *
  * 硬件：STM32F407ZET6 开发板
  *   K1   按键 -> PE0，上拉输入，按下为低电平
  *   L7   LED  -> PF6，低电平点亮，由 TIM10_CH1 输出 PWM
  *   TIM6 提供 1 ms 应用节拍
  ******************************************************************************
  */
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f4xx_hal.h"

/* ---------------- 引脚定义 ---------------- */
#define KEY1_Pin            GPIO_PIN_0
#define KEY1_GPIO_Port      GPIOE
#define KEY1_EXTI_IRQn      EXTI0_IRQn

#define LED_Pin             GPIO_PIN_6
#define LED_GPIO_Port       GPIOF

/* ---------------- 灯效参数（全部集中在头文件，便于按实验要求现场改） ----------------
 *
 * TIM10 挂在 APB2，APB2 定时器时钟 168 MHz。
 *   Prescaler = 84-1        -> 计数时钟 168 MHz / 84 = 2 MHz（1 个 tick = 0.5 us）
 *   Period    = 2000-1      -> PWM 周期 = 2 MHz / 2000 = 1 kHz（1 ms）
 * 下面所有时间都按 1 ms = 1000 个 tick 换算，改周期也不会让后面这些数字失效。
 *
 *   常亮         ：占空比固定 100%
 *   闪烁（500 ms 翻转一次，完整周期 1 s）：量化为四档亮度 25% / 50% / 75% / 100%
 *   呼吸（基础档）：一整个完整呼吸周期 2 s
 *   呼吸（改变档）：一整个完整呼吸周期 4 s
 */
#define PWM_PRESCALER           84U
#define PWM_PERIOD_TICKS        2000U
#define PWM_TICKS_PER_MS        1000U

#define STEP_MS                 500U                        /* 每次心跳/步进间隔 500 ms */
#define BLINK_FLIP_MS           500U                        /* 闪烁：翻转间隔 */
#define BREATH_PERIOD_MS_NORMAL 2000U                       /* 呼吸基础档完整周期 */
#define BREATH_PERIOD_MS_SLOW   4000U                       /* 呼吸改变档完整周期 */
#define BREATH_STEP_MS          20U                         /* 呼吸每 20 ms 更新一次占空比 */
#define LONG_PRESS_MS           2000U                       /* 长按判定门限 */
#define DEBOUNCE_MS             20U                         /* 消抖时间 */

#define PWM_FULL_TICKS          (PWM_PERIOD_TICKS - 1U)     /* 100% 的 CCR 值 */
#define PWM_HALF_TICKS          ((PWM_PERIOD_TICKS) / 2U)   /*  50% 的 CCR 值 */

/* ---------------- 灯效模式 ---------------- */
typedef enum
{
    MODE_STEADY = 0,   /* 常亮 */
    MODE_BLINK,        /* 闪烁 */
    MODE_BREATH,       /* 呼吸 */
    MODE_COUNT
} LedMode_t;

/* ---------------- 全局对象 ---------------- */
extern TIM_HandleTypeDef htim6;    /* 1 ms 应用节拍 */
extern TIM_HandleTypeDef htim10;   /* PWM 输出 */

void Error_Handler(void);
void SystemClock_Config(void);

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */