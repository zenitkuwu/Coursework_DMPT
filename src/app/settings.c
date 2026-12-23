#include "settings.h"

DoorSettings settings; //Структура настроек устройства
volatile uint8_t settings_mode = 0; //1 - включён режим настройки, 0 - обычный режим
volatile SettingsMenu settings_menu = SETTINGS_MENU_AUTO; //Какое меню открыто

void Settings_Init(void)
{
    settings.speed_index = SPEED_MEDIUM; //Средняя скорость по умолчанию
    settings.hold_time = 2000; //Время удержания 2 секунды (автоматический режим)
    settings.energy_hold_time = 1000; //Время удержания 1 секунда (энергосберегающий режим)
    settings.open_angle = 120; //Угол открытия 120 градусов
    settings.selected_setting = SET_SPEED; //Начинаем с настройки скорости
    settings_mode = 0; //Стартуем в обычном режиме
    settings_menu = SETTINGS_MENU_AUTO; //Меню по умолчанию
}

void Settings_Next(void)
{
    if(!settings_mode) return; //Переключаем только в режиме настройки
    if(settings_menu != SETTINGS_MENU_AUTO) return; //В энергосберегающем режиме один параметр

    if(settings.selected_setting == SET_SPEED) settings.selected_setting = SET_HOLD_TIME;
    else if(settings.selected_setting == SET_HOLD_TIME) settings.selected_setting = SET_OPEN_ANGLE;
    else settings.selected_setting = SET_SPEED;
}

void Settings_Update(uint16_t adc_value)
{
    if(!settings_mode) return; //Вне режима настройки потенциометр ничего не меняет

    if(settings_menu == SETTINGS_MENU_ENERGY) //Меню энергосберегающего режима
    {
        settings.energy_hold_time = 1000 + ((uint32_t)adc_value * 5000) / 4095; //Время 1...6 секунд
        return;
    }

    if(settings.selected_setting == SET_SPEED) //Настройка скорости
    {
        if(adc_value < 1365) settings.speed_index = SPEED_SLOW; //Первый диапазон - медленно
        else if(adc_value < 2730) settings.speed_index = SPEED_MEDIUM; //Второй диапазон - средне
        else settings.speed_index = SPEED_FAST; //Третий диапазон - быстро
    }
    else if(settings.selected_setting == SET_HOLD_TIME) //Время удержания автоматического режима
    {
        settings.hold_time = 1000 + ((uint32_t)adc_value * 5000) / 4095; //Время 1...6 секунд
    }
    else if(settings.selected_setting == SET_OPEN_ANGLE) //Настройка угла открытия
    {
        if(adc_value < 1365) settings.open_angle = 105; //Первый диапазон - 105 градусов
        else if(adc_value < 2730) settings.open_angle = 120; //Второй диапазон - 120 градусов
        else settings.open_angle = 180; //Третий диапазон - 180 градусов
    }
}
