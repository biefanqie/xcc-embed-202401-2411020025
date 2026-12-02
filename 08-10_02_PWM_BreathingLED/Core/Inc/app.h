/**
  ******************************************************************************
  * @file    app.h
  * @brief   应用层接口（灯效状态机）—— 本实验唯一需要改动的业务文件
  ******************************************************************************
  *
  * 设计约定：
  *   中断（EXTI0 / TIM6）只往结构体里放"候选事件"，不做任何耗时动作；
  *   主循环用 App_Task() 统一处理消抖、长按判定和模式切换。
  *   这样即使主循环某一段时间被拖慢，按键事件也不会丢。
  */
#ifndef __APP_H
#define __APP_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

/* 按键相关的全部共享状态 */
typedef struct
{
    volatile uint8_t  pending;      /* 有候选事件（由 EXTI0 置位） */
    volatile uint32_t tick;         /* 按下时刻的节拍数（由 EXTI0 记录） */
    uint8_t           last_level;   /* 稳定后的电平：1=松开，0=按下 */
    uint8_t           debounce_ms;  /* 消抖计数 */
    uint8_t           long_fired;   /* 本次按下是否已经触发过长按 */
    uint32_t          hold_ms;      /* 已经按住的毫秒数 */
} AppKey_t;

/* 灯效状态 */
typedef struct
{
    LedMode_t mode;         /* 当前模式 */
    uint8_t   breath_fast;  /* 呼吸档位：0=2 s 基础档，1=4 s 改变档 */
    uint32_t  step_ms;      /* 距离上次步进的毫秒数 */
    uint32_t  breath_ms;    /* 呼吸相位（ms） */
    uint8_t   blink_hi;     /* 闪烁当前处于亮/暗半周期 */
    uint32_t  ccr;          /* 当前写进 CCR1 的值，仅用于统计 */
} AppLed_t;

/* 主循环里需要访问的全部对象 */
typedef struct
{
    volatile uint32_t tick_1s;   /* TIM6 里的毫秒计数，主循环只读 */
    volatile uint8_t  tick_flag; /* "过了一个 1 ms"，主循环看到后清零 */
    AppKey_t key;
    AppLed_t led;
    uint32_t switched;  /* 模式切换次数，调试/报告用 */
    uint32_t cycles;    /* 已完成的心跳步数 */
} AppState_t;

extern AppState_t g_app;

void App_Init(void);            /* 上电初始化：清状态、把 PWM 起起来 */
void App_Task(void);            /* 主循环调用，处理全部逻辑 */
void App_OnExti(void);          /* EXTI0 中断里调用，只记候选事件 */
void App_OnTickIsr(void);       /* TIM6 中断里调用，只累加时间 */

#ifdef __cplusplus
}
#endif

#endif /* __APP_H */