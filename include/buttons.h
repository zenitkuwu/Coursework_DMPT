#ifndef BUTTONS_H
#define BUTTONS_H

#include <stdint.h>

#define BUTTON1_SHORT  (1U << 0)
#define BUTTON1_LONG   (1U << 1)
#define BUTTON2_SHORT  (1U << 2)
#define BUTTON2_LONG   (1U << 3)

extern volatile uint8_t button_events; //Накопленные события кнопок

void Buttons_Init(void); //Настройка EXTI3/EXTI4 и NVIC для кнопок PD3/PD4
void Buttons_Tick(void); //Обработка дребезга и длинного нажатия из SysTick

#endif
