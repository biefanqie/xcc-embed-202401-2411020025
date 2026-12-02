/**
  ******************************************************************************
  * @file    main.c
  * @brief   实验3：PWM 调光与按键控制呼吸灯
  *
  * 任务：用 STM32F407ZET6 开发板，基于 HAL 库实现一个按键控制的 LED 灯效程序。
  *       支持常亮 / 闪烁 / 呼吸三种模式，由 K1 按键循环切换。
  *       本实验在实验3 的按键中断与定时节拍程序基础上完成。
  *
  * 资源分配：
  *   K1   -> PE0，上拉输入 + 下降沿外部中断（EXTI0）捕获按键候选事件
  *   L7   -> PF6，复用为 TIM10_CH1，输出 1 kHz PWM
  *   TIM6 -> 1 ms 应用节拍，中断里只数时间
  *   主循环 -> 消抖、长按判定、模式切换、亮度更新
  ******************************************************************************
  */
#include "main.h"
#include "gpio.h"
#include "tim.h"
#include "app.h"

int main(void)
{
    /* 复位所有外设，初始化 Flash 接口和 SysTick */
    HAL_Init();

    /* 系统时钟：HSE 8 MHz 经 PLL 倍频到 168 MHz */
    SystemClock_Config();

    /* 外设初始化 */
    MX_GPIO_Init();
    MX_TIM6_Init();
    MX_TIM10_Init();

    /* 应用层初始化：清状态并把灯设为常亮 */
    App_Init();

    /* 启动前先把 PWM 通道打开（HAL 要求显式 Start，否则 CCR 写了也没波形） */
    if (HAL_TIM_PWM_Start(&htim10, TIM_CHANNEL_1) != HAL_OK)
    {
        Error_Handler();
    }

    /* 1 ms 节拍中断：TIM6 溢出进 TIM6_DAC_IRQHandler -> App_OnTickIsr() */
    if (HAL_TIM_Base_Start_IT(&htim6) != HAL_OK)
    {
        Error_Handler();
    }

    while (1)
    {
        /* 全部业务逻辑都在这里，主循环不再"忙等"，
         * 靠 tick_flag 把 1 ms 一次的执行节奏卡住。 */
        App_Task();
    }
}

/**
  * @brief  系统时钟配置
  *         HSE 8 MHz -> PLL(M=4, N=168, P=2) -> SYSCLK 168 MHz
  *         AHB 168 MHz / APB1 42 MHz(4分频) / APB2 84 MHz(2分频)
  */
void SystemClock_Config(void)
{
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};

    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

    osc.OscillatorType      = RCC_OSCILLATORTYPE_HSE;
    osc.HSEState            = RCC_HSE_ON;
    osc.PLL.PLLState        = RCC_PLL_ON;
    osc.PLL.PLLSource       = RCC_PLLSOURCE_HSE;
    osc.PLL.PLLM            = 4U;
    osc.PLL.PLLN            = 168U;
    osc.PLL.PLLP            = RCC_PLLP_DIV2;
    osc.PLL.PLLQ            = 7U;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK)
    {
        Error_Handler();
    }

    clk.ClockType      = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                       | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider  = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV4;
    clk.APB2CLKDivider = RCC_HCLK_DIV2;
    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_5) != HAL_OK)
    {
        Error_Handler();
    }
}

/**
  * @brief  出错时停在这里
  */
void Error_Handler(void)
{
    __disable_irq();
    while (1)
    {
    }
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
    (void)file;
    (void)line;
}
#endif