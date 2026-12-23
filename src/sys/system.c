#include "system.h"
#include "buttons.h"

volatile uint32_t GlobalTickCount = 0; //Глобальный счетчик системного времени

void __RCC_init(void)
{
    SET_BIT(RCC -> CR, RCC_CR_HSION); //Включаем внутренний резонатор HSI
    while(READ_BIT(RCC -> CR, RCC_CR_HSIRDY) == 0); //Ожидаем готовности HSI

    SET_BIT(RCC -> APB1ENR, RCC_APB1ENR_PWREN); //Включаем тактирование блока питания
    MODIFY_REG(PWR -> CR, PWR_CR_VOS_Msk, PWR_CR_VOS); //Режим Scale 1 для 180 МГц

    CLEAR_REG(RCC -> PLLCFGR); //Очищаем настройки PLL
    MODIFY_REG(RCC -> PLLCFGR, RCC_PLLCFGR_PLLM_Msk, 8); //M = 8: 16 / 8 = 2 МГц
    MODIFY_REG(RCC -> PLLCFGR, RCC_PLLCFGR_PLLN_Msk, 180 << RCC_PLLCFGR_PLLN_Pos); //N = 180: 2 * 180 = 360 МГц
    MODIFY_REG(RCC -> PLLCFGR, RCC_PLLCFGR_PLLP_Msk, 0); //P = 2: SYSCLK = 180 МГц
    MODIFY_REG(RCC -> PLLCFGR, RCC_PLLCFGR_PLLQ_Msk, 7 << RCC_PLLCFGR_PLLQ_Pos); //Q = 7

    SET_BIT(RCC -> CR, RCC_CR_PLLON); //Включаем PLL
    while(READ_BIT(RCC -> CR, RCC_CR_PLLRDY) == 0); //Ожидаем запуск PLL

    MODIFY_REG(FLASH -> ACR, FLASH_ACR_LATENCY_Msk, FLASH_ACR_LATENCY_5WS); //5 тактов ожидания Flash
    SET_BIT(FLASH -> ACR, FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN); //Включаем кэш и предвыборку

    CLEAR_BIT(RCC -> CFGR, RCC_CFGR_HPRE_Msk); //AHB = 180 МГц
    MODIFY_REG(RCC -> CFGR, RCC_CFGR_PPRE1_Msk, RCC_CFGR_PPRE1_DIV4); //APB1 = 45 МГц
    MODIFY_REG(RCC -> CFGR, RCC_CFGR_PPRE2_Msk, RCC_CFGR_PPRE2_DIV2); //APB2 = 90 МГц
    MODIFY_REG(RCC -> CFGR, RCC_CFGR_SW_Msk, RCC_CFGR_SW_PLL); //Выбираем PLL
    while(READ_BIT(RCC -> CFGR, RCC_CFGR_SWS_Msk) != RCC_CFGR_SWS_PLL); //Ждем переключения
}

void __GPIO_init(void)
{
    SET_BIT(RCC -> AHB1ENR, RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_GPIODEN | RCC_AHB1ENR_GPIOFEN); //Тактирование GPIOB, GPIOD, GPIOF

    //PD3 и PD4 - кнопки, активный уровень низкий
    CLEAR_BIT(GPIOD -> MODER, GPIO_MODER_MODE3_Msk | GPIO_MODER_MODE4_Msk); //Режим входа
    MODIFY_REG(GPIOD -> PUPDR, GPIO_PUPDR_PUPD3_Msk | GPIO_PUPDR_PUPD4_Msk,
                               GPIO_PUPDR_PUPD3_0 | GPIO_PUPDR_PUPD4_0); //Подтяжка к питанию

    //PF13 - вход PIR-датчика
    CLEAR_BIT(GPIOF -> MODER, GPIO_MODER_MODE13_Msk); //Режим входа
    CLEAR_BIT(GPIOF -> PUPDR, GPIO_PUPDR_PUPD13_Msk); //Без подтяжки

    //Светодиоды: PD13, PD12, PD11, PB6, PB2, PF14
    MODIFY_REG(GPIOD -> MODER, GPIO_MODER_MODE13_Msk | GPIO_MODER_MODE12_Msk | GPIO_MODER_MODE11_Msk,
                               GPIO_MODER_MODE13_0 | GPIO_MODER_MODE12_0 | GPIO_MODER_MODE11_0); //Режим выхода
    MODIFY_REG(GPIOB -> MODER, GPIO_MODER_MODE6_Msk | GPIO_MODER_MODE2_Msk,
                               GPIO_MODER_MODE6_0 | GPIO_MODER_MODE2_0);
    MODIFY_REG(GPIOF -> MODER, GPIO_MODER_MODE14_Msk, GPIO_MODER_MODE14_0);

    CLEAR_BIT(GPIOD -> OTYPER, GPIO_OTYPER_OT_13 | GPIO_OTYPER_OT_12 | GPIO_OTYPER_OT_11); //Push-Pull
    CLEAR_BIT(GPIOB -> OTYPER, GPIO_OTYPER_OT_6 | GPIO_OTYPER_OT_2);
    CLEAR_BIT(GPIOF -> OTYPER, GPIO_OTYPER_OT_14);

    CLEAR_BIT(GPIOD -> PUPDR, GPIO_PUPDR_PUPD13_Msk | GPIO_PUPDR_PUPD12_Msk | GPIO_PUPDR_PUPD11_Msk); //Без подтяжек
    CLEAR_BIT(GPIOB -> PUPDR, GPIO_PUPDR_PUPD6_Msk | GPIO_PUPDR_PUPD2_Msk);
    CLEAR_BIT(GPIOF -> PUPDR, GPIO_PUPDR_PUPD14_Msk);
}

void __ADC_init(void)
{
    //Включаем тактирование GPIOA и АЦП1
    SET_BIT(RCC -> AHB1ENR, RCC_AHB1ENR_GPIOAEN);
    SET_BIT(RCC -> APB2ENR, RCC_APB2ENR_ADC1EN);

    //PA0 - аналоговый вход ADC1_IN0
    MODIFY_REG(GPIOA -> MODER, GPIO_MODER_MODER0_Msk, GPIO_MODER_MODER0_Msk); //Analog mode
    CLEAR_BIT(GPIOA -> PUPDR, GPIO_PUPDR_PUPD0_Msk); //Отключаем подтяжку

    //Делитель тактирования АЦП: APB2 = 90 МГц -> 90 / 4 = 22.5 МГц
    MODIFY_REG(ADC -> CCR, ADC_CCR_ADCPRE_Msk, ADC_CCR_ADCPRE_0);

    //Настройка регистра управления 1 (CR1)
    CLEAR_REG(ADC1 -> CR1);
    CLEAR_BIT(ADC1 -> CR1, ADC_CR1_RES); //Разрешение 12 бит
    CLEAR_BIT(ADC1 -> CR1, ADC_CR1_SCAN); //Режим сканирования выключен (один канал)

    //Настройка регистра управления 2 (CR2)
    CLEAR_REG(ADC1 -> CR2);
    CLEAR_BIT(ADC1 -> CR2, ADC_CR2_ALIGN); //Выравнивание по правому краю
    CLEAR_BIT(ADC1 -> CR2, ADC_CR2_CONT); //Одиночное преобразование

    //Время выборки канала 0 - 84 цикла
    MODIFY_REG(ADC1 -> SMPR2, ADC_SMPR2_SMP0_Msk, ADC_SMPR2_SMP0_2);

    //Одно преобразование в последовательности
    CLEAR_REG(ADC1 -> SQR1);
    //Первым в последовательности читаем канал 0
    CLEAR_REG(ADC1 -> SQR3);

    //Включаем АЦП
    SET_BIT(ADC1 -> CR2, ADC_CR2_ADON);
}

void __TIM1_init(void)
{
    //Включаем тактирование TIM1 и GPIOE
    SET_BIT(RCC -> APB2ENR, RCC_APB2ENR_TIM1EN);
    SET_BIT(RCC -> AHB1ENR, RCC_AHB1ENR_GPIOEEN);

    //PE9 - альтернативная функция TIM1_CH1 (AF1)
    CLEAR_BIT(GPIOE -> MODER, GPIO_MODER_MODER9_Msk);
    SET_BIT(GPIOE -> MODER, (2U << GPIO_MODER_MODER9_Pos)); //AF mode
    CLEAR_BIT(GPIOE -> AFR[1], GPIO_AFRH_AFSEL9_Msk);
    SET_BIT(GPIOE -> AFR[1], GPIO_AFRH_AFSEL9_0); //AF1

    //Предделитель 180: 180 МГц / 180 = 1 МГц, один отсчет = 1 мкс
    TIM1 -> PSC = 180 - 1;
    //Период 20000 отсчетов = 20 мс (частота 50 Гц)
    TIM1 -> ARR = 20000 - 1;
    //Начальное положение сервопривода - середина диапазона (1.5 мс)
    TIM1 -> CCR1 = 1500;

    //Канал 1 работает на выход
    CLEAR_BIT(TIM1 -> CCMR1, TIM_CCMR1_CC1S_Msk);
    //Включаем предварительную загрузку регистра сравнения
    SET_BIT(TIM1 -> CCMR1, TIM_CCMR1_OC1PE);
    //Настраиваем режим ШИМ 1 (110)
    CLEAR_BIT(TIM1 -> CCMR1, TIM_CCMR1_OC1M_Msk);
    SET_BIT(TIM1 -> CCMR1, (6U << TIM_CCMR1_OC1M_Pos));
    //Разрешаем выход канала 1
    SET_BIT(TIM1 -> CCER, TIM_CCER_CC1E);
    //Включаем главный выход (обязательно для TIM1)
    SET_BIT(TIM1 -> BDTR, TIM_BDTR_MOE);

    //Предварительная загрузка ARR
    SET_BIT(TIM1 -> CR1, TIM_CR1_ARPE);
    //Генерируем событие обновления для применения настроек
    TIM1 -> EGR |= TIM_EGR_UG;
    //Запускаем таймер
    SET_BIT(TIM1 -> CR1, TIM_CR1_CEN);
}

void __SysTick_init(void)
{
    CLEAR_REG(SysTick -> CTRL); //Сбрасываем настройки SysTick
    MODIFY_REG(SysTick -> LOAD, SysTick_LOAD_RELOAD_Msk, 180000 - 1); //Период 1 мс при 180 МГц
    CLEAR_REG(SysTick -> VAL); //Сбрасываем счетчик
    SET_BIT(SysTick -> CTRL, SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_TICKINT_Msk | SysTick_CTRL_ENABLE_Msk); //Запускаем
}

void SysTick_Handler(void)
{
    GlobalTickCount++; //Увеличиваем системное время на 1 мс
    Buttons_Tick(); //Обрабатываем дребезг и длинное нажатие кнопок
}
