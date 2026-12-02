/**
  ******************************************************************************
  * @file    gpio.c
  * @brief   K1（PE0）与 L7（PF6）的 GPIO 初始化
  ******************************************************************************
  *
  * 注意两个引脚的配置完全相反：
  *   K1 是输入，板上已经焊了上拉电阻（按实验指导书"上拉，按下低电平"），
  *      所以这里还要打开 MCU 内部上拉做冗余，防止排线接触不良时电平漂浮。
  *   L7 是输出，但**它不在这里直接推挽输出**——PF6 需要在 TIM10 的
  *      MspInit 里被复用到 AF3，否则定时器的波形出不来。
  *      这里做成"先当普通推挽输出把灯关掉"，MspInit 之后自动接管。
  */
#include "gpio.h"

void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef init = {0};

    /* 两个口都要先开时钟，否则下面写寄存器全无效 */
    __HAL_RCC_GPIOE_CLK_ENABLE();
    __HAL_RCC_GPIOF_CLK_ENABLE();

    /* ---------- L7：先把 PF6 拉高（灯灭），再配置成推挽输出 ---------- */
    HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_SET);

    init.Pin   = LED_Pin;
    init.Mode  = GPIO_MODE_OUTPUT_PP;
    init.Pull  = GPIO_NOPULL;
    init.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(LED_GPIO_Port, &init);

    /* ---------- K1：PE0 上拉输入，下降沿触发中断 ---------- */
    init.Pin  = KEY1_Pin;
    init.Mode = GPIO_MODE_IT_FALLING;
    init.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(KEY1_GPIO_Port, &init);

    /* NVIC：按键优先级略高于 1 ms 节拍，保证按下时刻的时间戳准一些 */
    HAL_NVIC_SetPriority(KEY1_EXTI_IRQn, 2, 0);
    HAL_NVIC_EnableIRQ(KEY1_EXTI_IRQn);
}