#include "buttons.h"
#include "system.h"
#include "stm32f4xx.h"

#define BUTTON_FILTER_TIME 30U   //Время подавления дребезга, мс
#define BUTTON_LONG_TIME   1000U //Время длинного нажатия, мс

volatile uint8_t button_events = 0; //Накопленные события кнопок

static uint8_t button1_stable = 1; //Устойчивое состояние (1 - отпущена)
static uint8_t button2_stable = 1;
static uint8_t button1_last = 1; //Уровень на входе, зафиксированный прерыванием EXTI3
static uint8_t button2_last = 1;
static uint32_t button1_change_time = 0; //Время последнего фронта
static uint32_t button2_change_time = 0;
static uint32_t button1_press_time = 0; //Время подтверждённого нажатия
static uint32_t button2_press_time = 0;
static uint8_t button1_long_handled = 0; //Флаг обработки длинного нажатия
static uint8_t button2_long_handled = 0;

void Buttons_Init(void)
{
    SET_BIT(RCC -> APB2ENR, RCC_APB2ENR_SYSCFGEN); //Включаем тактирование SYSCFG

    //Настраиваем мультиплексоры линий EXTI3 на PD3 и EXTI4 на PD4
    MODIFY_REG(SYSCFG -> EXTICR[0], SYSCFG_EXTICR1_EXTI3_Msk, SYSCFG_EXTICR1_EXTI3_PD);
    MODIFY_REG(SYSCFG -> EXTICR[1], SYSCFG_EXTICR2_EXTI4_Msk, SYSCFG_EXTICR2_EXTI4_PD);

    //Разрешаем прерывания по линиям 3 и 4
    SET_BIT(EXTI -> IMR, EXTI_IMR_MR3 | EXTI_IMR_MR4);
    //Срабатывание и по нарастающему, и по спадающему фронту
    SET_BIT(EXTI -> RTSR, EXTI_RTSR_TR3 | EXTI_RTSR_TR4);
    SET_BIT(EXTI -> FTSR, EXTI_FTSR_TR3 | EXTI_FTSR_TR4);

    //Сбрасываем флаги прерываний
    EXTI -> PR = EXTI_PR_PR3 | EXTI_PR_PR4;

    //Приоритет и включение прерываний EXTI3 и EXTI4
    NVIC_SetPriority(EXTI3_IRQn, NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 0, 0));
    NVIC_ClearPendingIRQ(EXTI3_IRQn);
    NVIC_EnableIRQ(EXTI3_IRQn);

    NVIC_SetPriority(EXTI4_IRQn, NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 0, 0));
    NVIC_ClearPendingIRQ(EXTI4_IRQn);
    NVIC_EnableIRQ(EXTI4_IRQn);
}

void EXTI3_IRQHandler(void) //Прерывание кнопки 1 (PD3)
{
    if((EXTI -> PR & EXTI_PR_PR3) != 0)
    {
        EXTI -> PR = EXTI_PR_PR3; //Сброс флага прерывания
        button1_last = (READ_BIT(GPIOD -> IDR, GPIO_IDR_ID3) != 0); //1 - отпущена, 0 - нажата
        button1_change_time = GlobalTickCount; //Запоминаем время фронта
    }
}

void EXTI4_IRQHandler(void) //Прерывание кнопки 2 (PD4)
{
    if((EXTI -> PR & EXTI_PR_PR4) != 0)
    {
        EXTI -> PR = EXTI_PR_PR4; //Сброс флага прерывания
        button2_last = (READ_BIT(GPIOD -> IDR, GPIO_IDR_ID4) != 0); //1 - отпущена, 0 - нажата
        button2_change_time = GlobalTickCount; //Запоминаем время фронта
    }
}

void Buttons_Tick(void) //Вызывается из SysTick_Handler каждые 1 мс
{
    uint32_t tick = GlobalTickCount;

    //Кнопка 1: подтверждаем новое состояние после 30 мс без фронтов
    if(button1_stable != button1_last && (uint32_t)(tick - button1_change_time) >= BUTTON_FILTER_TIME)
    {
        button1_stable = button1_last;

        if(button1_stable == 0) //Нажатие подтверждено
        {
            button1_press_time = tick;
            button1_long_handled = 0;
        }
        else //Кнопка отпущена
        {
            if(button1_long_handled == 0) button_events |= BUTTON1_SHORT;
        }
    }

    //Кнопка 1: длинное нажатие
    if(button1_stable == 0 && button1_long_handled == 0)
    {
        if((uint32_t)(tick - button1_press_time) >= BUTTON_LONG_TIME)
        {
            button_events |= BUTTON1_LONG;
            button1_long_handled = 1;
        }
    }

    //Кнопка 2: подтверждаем новое состояние после 30 мс без фронтов
    if(button2_stable != button2_last && (uint32_t)(tick - button2_change_time) >= BUTTON_FILTER_TIME)
    {
        button2_stable = button2_last;

        if(button2_stable == 0) //Нажатие подтверждено
        {
            button2_press_time = tick;
            button2_long_handled = 0;
        }
        else //Кнопка отпущена
        {
            if(button2_long_handled == 0) button_events |= BUTTON2_SHORT;
        }
    }

    //Кнопка 2: длинное нажатие
    if(button2_stable == 0 && button2_long_handled == 0)
    {
        if((uint32_t)(tick - button2_press_time) >= BUTTON_LONG_TIME)
        {
            button_events |= BUTTON2_LONG;
            button2_long_handled = 1;
        }
    }
}
