#pragma once
#include <stdint.h>
typedef struct {int unused;} TIM_HandleTypeDef;
typedef struct {int unused;} GPIO_TypeDef;
extern GPIO_TypeDef fake_gpio;
#define GPIOC (&fake_gpio)
#define GPIO_PIN_5 (1U<<5)
#define GPIO_PIN_6 (1U<<6)
uint32_t HAL_GetTick(void);
