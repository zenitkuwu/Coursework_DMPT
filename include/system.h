#ifndef SYSTEM_H
#define SYSTEM_H

#include "stm32f4xx.h"
#include <stdint.h>

extern volatile uint32_t GlobalTickCount; //Глобальный счетчик времени (мс)

void __RCC_init(void);
void __GPIO_init(void);
void __ADC_init(void);
void __TIM1_init(void);
void __SysTick_init(void);

#endif
