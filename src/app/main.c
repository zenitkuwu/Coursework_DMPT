#include "system.h"
#include "adc.h"
#include "timer.h"
#include "buttons.h"
#include "settings.h"
#include "door.h"
#include "indicators.h"

int main(void)
{
    __RCC_init(); //Настраиваем тактирование микроконтроллера
    __GPIO_init(); //Настраиваем порты ввода-вывода
    Buttons_Init(); //Настраиваем прерывания EXTI3/EXTI4 для кнопок PD3/PD4
    __ADC_init(); //Настраиваем АЦП
    __TIM1_init(); //Настраиваем TIM1 для сервопривода
    __SysTick_init(); //Запускаем системный таймер

    Settings_Init(); //Начальные настройки
    Door_Init(); //Начальное положение двери
    Indicators_Init(); //Выключаем светодиоды

    uint32_t adc_update_time = 0; //Время последнего опроса АЦП
    uint32_t led_update_time = 0; //Время последнего обновления светодиодов

    while(1)
    {
        uint8_t events = button_events; //Забираем накопленные события кнопок
        button_events = 0;

        if(events & BUTTON1_SHORT) //Короткое нажатие первой кнопки
        {
            if(settings_mode) //Если уже в настройках - выходим
            {
                settings_mode = 0;
            }
            else if(door_mode == MODE_AUTOMATIC) //Из автоматического режима - меню авто
            {
                settings_menu = SETTINGS_MENU_AUTO;
                settings.selected_setting = SET_SPEED;
                settings_mode = 1;
            }
            else if(door_mode == MODE_ENERGY_SAVE) //Из энергосберегающего - только время
            {
                settings_menu = SETTINGS_MENU_ENERGY;
                settings.selected_setting = SET_ENERGY_TIME;
                settings_mode = 1;
            }
        }

        if(events & BUTTON1_LONG) //Длинное нажатие первой кнопки
        {
            if(settings_mode && settings_menu == SETTINGS_MENU_AUTO) //Переключение пунктов меню авто
            {
                Settings_Next();
                Indicators_Blink();
            }
        }

        if(events & BUTTON2_SHORT) //Короткое нажатие второй кнопки
        {
            door_enabled = !door_enabled; //Включение/выключение автоматики
        }

        if(events & BUTTON2_LONG) //Длинное нажатие второй кнопки
        {
            if(settings_mode) settings_mode = 0; //Закрываем меню настроек

            if(door_mode == MODE_AUTOMATIC) door_mode = MODE_ALWAYS_OPEN;
            else if(door_mode == MODE_ALWAYS_OPEN) door_mode = MODE_ENERGY_SAVE;
            else door_mode = MODE_AUTOMATIC;
        }

        if((uint32_t)(GlobalTickCount - adc_update_time) >= 20U) //АЦП каждые 20 мс
        {
            adc_update_time = GlobalTickCount;
            ADC_Update();
            Settings_Update(adc_value);
        }

        Door_Update(); //Обновляем состояние двери

        if((uint32_t)(GlobalTickCount - led_update_time) >= 50U) //Светодиоды каждые 50 мс
        {
            led_update_time = GlobalTickCount;
            Indicators_Update();
        }
    }
}
