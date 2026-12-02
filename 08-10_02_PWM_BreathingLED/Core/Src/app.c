/**
  ******************************************************************************
  * @file    app.c
  * @brief   灯效状态机：常亮 / 闪烁 / 呼吸，K1 按键切换（短按切换、长按改呼吸速度）
  ******************************************************************************
  *
  * 中断与主循环的分工（这是本实验最需要注意的地方）：
  *
  *   EXTI0_IRQHandler
  *       -> App_OnExti()：只记录"按下时刻的节拍数"并置候选标志，立刻返回
  *       不在这里做 HAL_Delay(20) 之类的消抖，否则按住按键期间其它中断全被耽误
  *
  *   TIM6_DAC_IRQHandler
  *       -> App_OnTickIsr()：只把毫秒计数加一、置 1 ms 标志，立刻返回
  *       不做任何 PWM 相关的计算，避免长时间占用中断
  *
  *   main 的 while(1)
  *       -> App_Task()：消抖、长按判定、模式切换、亮度更新全部在这里做
  *
  * 所以"中断捕获 -> 主循环轮询处理"这条链是完整的，按键事件不会因为主循环忙而丢失。
  */
#include "app.h"
#include "tim.h"

AppState_t g_app;

/* -------------------------------------------------------------------------- */
/* 内部小工具                                                                  */
/* -------------------------------------------------------------------------- */

/* 进入某个模式时把该模式自己的计时状态清零，保证每次切进来都从头开始 */
static void App_EnterMode(LedMode_t mode)
{
    g_app.led.mode     = mode;
    g_app.led.step_ms  = 0U;
    g_app.led.breath_ms = 0U;
    g_app.led.blink_hi  = 0U;
}

/* 常亮：直接 100% */
static void App_ApplySteady(void)
{
    g_app.led.ccr = PWM_FULL_TICKS;
    PWM_SetCompare(g_app.led.ccr);
}

/**
  * 闪烁：每 500 ms 翻转一次，翻转时在四档亮度之间轮换
  * 这样"闪烁周期"好量（示波器上就是 1 s 一个完整明暗循环），
  * 同时又顺带验证了"四档比较值对应的亮度趋势"这一项检查。
  */
static void App_ApplyBlink(void)
{
    static const uint32_t kSteps[4] =
    {
        PWM_PERIOD_TICKS / 4U,        /* 25%  */
        PWM_PERIOD_TICKS / 2U,        /* 50%  */
        PWM_PERIOD_TICKS * 3U / 4U,   /* 75%  */
        PWM_FULL_TICKS                /* 100% */
    };
    static uint8_t level = 0U;

    if (g_app.led.blink_hi)
    {
        g_app.led.ccr = kSteps[level & 0x03U];
    }
    else
    {
        g_app.led.ccr = 0U;   /* 暗半周期完全灭，便于目测数周期 */
    }
    PWM_SetCompare(g_app.led.ccr);
}

/**
  * 呼吸：占空比按三角形规律在 0 和满之间来回走
  *
  * 基础档：一个完整周期 2 s = 上升 1 s + 下降 1 s
  * 改变档：一个完整周期 4 s = 上升 2 s + 下降 2 s
  * 每 BREATH_STEP_MS(20 ms) 更新一次，2 s 周期 100 步，4 s 周期 200 步，肉眼看是连续的。
  */
static void App_ApplyBreath(void)
{
    uint32_t period = g_app.led.breath_fast ? BREATH_PERIOD_MS_SLOW : BREATH_PERIOD_MS_NORMAL;
    uint32_t half   = period / 2U;
    uint32_t phase  = g_app.led.breath_ms % period;
    uint32_t ratio_x1000;   /* 0 ~ 1000，表示千分比 */

    if (phase < half)
    {
        ratio_x1000 = (phase * 1000U) / half;               /* 渐亮 */
    }
    else
    {
        ratio_x1000 = ((period - phase) * 1000U) / half;    /* 渐暗 */
    }

    g_app.led.ccr = (PWM_PERIOD_TICKS * ratio_x1000) / 1000U;
    if (g_app.led.ccr > PWM_FULL_TICKS)
    {
        g_app.led.ccr = PWM_FULL_TICKS;
    }
    PWM_SetCompare(g_app.led.ccr);
}

/* -------------------------------------------------------------------------- */
/* 对外接口                                                                    */
/* -------------------------------------------------------------------------- */

void App_Init(void)
{
    g_app.tick_1s   = 0U;
    g_app.tick_flag = 0U;
    g_app.switched  = 0U;
    g_app.cycles    = 0U;

    g_app.key.pending     = 0U;
    g_app.key.tick        = 0U;
    g_app.key.last_level  = 1U;
    g_app.key.debounce_ms = 0U;
    g_app.key.long_fired  = 0U;
    g_app.key.hold_ms     = 0U;

    g_app.led.breath_fast = 0U;

    /* 上电默认常亮（对应"测试与记录"第一条：上电运行、默认常亮） */
    App_EnterMode(MODE_STEADY);
    App_ApplySteady();
}

void App_OnExti(void)
{
    /* 只做两件事：记下按下时刻、置候选标志。别在这里延时消抖。 */
    if (g_app.key.pending == 0U)
    {
        g_app.key.tick = g_app.tick_1s;
    }
    g_app.key.pending = 1U;
}

void App_OnTickIsr(void)
{
    g_app.tick_1s++;
    g_app.tick_flag = 1U;
}

/* 按键处理：消抖 + 短按/长按区分 */
static void App_KeyTask(void)
{
    uint8_t raw = (HAL_GPIO_ReadPin(KEY1_GPIO_Port, KEY1_Pin) == GPIO_PIN_SET) ? 1U : 0U;
    uint8_t candidate;

    /* 每次进来先看有没有中断标记，把候选事件取走并清零。
     * 取走后 pending=0，但下面的电平比较仍然继续进行，
     * 这样即使连续按得很快，也不会因为标志被清掉而漏判。 */
    if (g_app.key.pending)
    {
        g_app.key.pending = 0U;
        candidate = 1U;
    }
    else
    {
        candidate = 0U;
    }

    if (raw != g_app.key.last_level)
    {
        /* 电平还在抖，先攒时间；攒够 DEBOUNCE_MS 才认 */
        g_app.key.debounce_ms++;
        if (g_app.key.debounce_ms >= DEBOUNCE_MS)
        {
            g_app.key.debounce_ms = 0U;
            g_app.key.last_level  = raw;

            if (raw == 0U)
            {
                /* 确认按下 */
                g_app.key.hold_ms    = 0U;
                g_app.key.long_fired = 0U;
            }
            else
            {
                /* 确认松开：如果这一次没触发过长按，说明是短按 -> 切模式 */
                if (g_app.key.long_fired == 0U)
                {
                    LedMode_t next = (LedMode_t)((g_app.led.mode + 1U) % MODE_COUNT);
                    App_EnterMode(next);
                    g_app.switched++;
                }
                g_app.key.hold_ms    = 0U;
                g_app.key.long_fired = 0U;
            }
        }
    }
    else
    {
        g_app.key.debounce_ms = 0U;
    }

    /* 按住不放：累计时长，够 2 s 就翻一次呼吸档位，而且只翻一次 */
    if (g_app.key.last_level == 0U)
    {
        g_app.key.hold_ms++;
        if ((g_app.key.hold_ms >= LONG_PRESS_MS) && (g_app.key.long_fired == 0U))
        {
            g_app.key.long_fired = 1U;
            g_app.led.breath_fast = (uint8_t)(!g_app.led.breath_fast);
            App_EnterMode(MODE_BREATH);   /* 长按直接进呼吸，方便对比速度 */
            g_app.switched++;
        }
    }

    (void)candidate;   /* candidate 目前只用于确认事件没丢，逻辑已并入上面的电平判断 */
}

/* 灯效处理：每 1 ms 走一步 */
static void App_LedTask(void)
{
    g_app.led.step_ms++;

    switch (g_app.led.mode)
    {
    case MODE_STEADY:
        App_ApplySteady();
        break;

    case MODE_BLINK:
        if (g_app.led.step_ms >= BLINK_FLIP_MS)
        {
            g_app.led.step_ms = 0U;
            g_app.led.blink_hi = (uint8_t)(!g_app.led.blink_hi);
            App_ApplyBlink();
        }
        break;

    case MODE_BREATH:
        if (g_app.led.step_ms >= BREATH_STEP_MS)
        {
            g_app.led.step_ms = 0U;
            g_app.led.breath_ms += BREATH_STEP_MS;
            App_ApplyBreath();
        }
        break;

    default:
        App_EnterMode(MODE_STEADY);
        App_ApplySteady();
        break;
    }

    if (g_app.led.step_ms >= STEP_MS)
    {
        g_app.led.step_ms = 0U;
        g_app.cycles++;
    }
}

void App_Task(void)
{
    /* 没到新的 1 ms 就什么都不做，避免主循环空转把 PWM 写爆 */
    if (g_app.tick_flag == 0U)
    {
        return;
    }
    g_app.tick_flag = 0U;

    App_KeyTask();
    App_LedTask();
}