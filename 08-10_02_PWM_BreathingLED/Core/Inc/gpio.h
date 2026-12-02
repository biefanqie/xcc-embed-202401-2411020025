/**
  ******************************************************************************
  * @file    gpio.h
  * @brief   GPIO 初始化：K1 按键（PE0）与 L7 LED（PF6）
  ******************************************************************************
  */
#ifndef __GPIO_H
#define __GPIO_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

void MX_GPIO_Init(void);

#ifdef __cplusplus
}
#endif

#endif /* __GPIO_H */