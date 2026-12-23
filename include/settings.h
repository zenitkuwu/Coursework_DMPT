#ifndef SETTINGS_H
#define SETTINGS_H

#include <stdint.h>

typedef enum
{
    SPEED_SLOW = 0,   //Медленно
    SPEED_MEDIUM = 1, //Средне
    SPEED_FAST = 2    //Быстро
} DoorSpeed;

typedef enum
{
    SET_SPEED = 0,  //Скорость (автоматический режим)
    SET_HOLD_TIME,  //Время удержания (автоматический режим)
    SET_OPEN_ANGLE, //Угол открытия (автоматический режим)
    SET_ENERGY_TIME //Время удержания (энергосберегающий режим)
} SettingType;

typedef enum
{
    SETTINGS_MENU_AUTO = 0, //Меню настроек автоматического режима
    SETTINGS_MENU_ENERGY    //Меню настроек энергосберегающего режима
} SettingsMenu;

typedef struct
{
    DoorSpeed speed_index; //Текущая скорость: SPEED_SLOW / SPEED_MEDIUM / SPEED_FAST
    uint16_t hold_time; //Время удержания двери в автоматическом режиме, мс
    uint16_t energy_hold_time; //Время удержания двери в энергосберегающем режиме, мс
    uint8_t open_angle; //Абсолютный угол открытия двери (105/120/180 градусов)
    SettingType selected_setting; //Текущая изменяемая настройка
} DoorSettings;

extern DoorSettings settings; //Структура настроек устройства
extern volatile uint8_t settings_mode; //1 - включён режим настройки, 0 - обычный режим
extern volatile SettingsMenu settings_menu; //Какое меню настроек открыто

void Settings_Init(void);
void Settings_Next(void);
void Settings_Update(uint16_t adc_value);

#endif
