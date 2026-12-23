#include "indicators.h"
#include "door.h"
#include "settings.h"
#include "system.h"
#include "stm32f4xx.h"

#define BLINK_DURATION  400U //Длительность мигания светодиодов настроек, мс
#define BLINK_PERIOD    100U //Период мигания, мс

static GPIO_TypeDef *led_ports[6] = {GPIOD, GPIOD, GPIOD, GPIOB, GPIOB, GPIOF}; //Порты светодиодов
static const uint32_t led_pins[6] = {GPIO_BSRR_BS13, GPIO_BSRR_BS12, GPIO_BSRR_BS11,
                                     GPIO_BSRR_BS6, GPIO_BSRR_BS2, GPIO_BSRR_BS14}; //Пины светодиодов

static uint32_t blink_start = 0; //Момент начала мигания
static uint8_t blink_active = 0; //Флаг мигания

static void LED_Set(uint8_t led, uint8_t state)
{
    if(state) led_ports[led] -> BSRR = led_pins[led]; //Включаем светодиод
    else led_ports[led] -> BSRR = led_pins[led] << 16; //Выключаем светодиод
}

void Indicators_Init(void)
{
    for(uint8_t i = 0; i < 6; i++) LED_Set(i, 0); //Выключаем все светодиоды
    blink_active = 0;
}

void Indicators_Blink(void)
{
    blink_start = GlobalTickCount; //Запоминаем начало мигания
    blink_active = 1;
}

void Indicators_Update(void)
{
    uint8_t blinking = 0; //Идет ли сейчас мигание
    uint8_t blink_on = 0; //Состояние мигающих светодиодов

    if(blink_active)
    {
        uint32_t elapsed = GlobalTickCount - blink_start; //Прошло с начала мигания

        if(elapsed < BLINK_DURATION)
        {
            blinking = 1;
            blink_on = (uint8_t)((elapsed / BLINK_PERIOD) & 1U); //Переключаем каждые 100 мс
        }
        else
        {
            blink_active = 0;
        }
    }

    for(uint8_t i = 0; i < 6; i++) LED_Set(i, 0); //Гасим все светодиоды

    if(!door_enabled) return; //При выключенной автоматике индикация не горит

    LED_Set((uint8_t)door_mode, 1); //Светодиод текущего режима

    if(!settings_mode) return; //Вне режима настроек светодиоды 4-6 не горят

    if(blinking) //Мигаем только тремя светодиодами настроек
    {
        for(uint8_t i = 3; i < 6; i++) LED_Set(i, blink_on);
        return;
    }

    if(settings.selected_setting == SET_SPEED) //Показываем выбранную скорость
    {
        LED_Set(3 + settings.speed_index, 1);
    }
    else if(settings.selected_setting == SET_HOLD_TIME) //Показываем диапазон времени удержания (авто)
    {
        uint8_t index;
        if(settings.hold_time < 2670) index = 0;
        else if(settings.hold_time < 4340) index = 1;
        else index = 2;
        LED_Set(3 + index, 1);
    }
    else if(settings.selected_setting == SET_ENERGY_TIME) //Показываем диапазон времени удержания (энергосберегающий)
    {
        uint8_t index;
        if(settings.energy_hold_time < 2670) index = 0;
        else if(settings.energy_hold_time < 4340) index = 1;
        else index = 2;
        LED_Set(3 + index, 1);
    }
    else //Показываем выбранный угол открытия
    {
        uint8_t index;
        if(settings.open_angle == 105) index = 0;
        else if(settings.open_angle == 120) index = 1;
        else index = 2;
        LED_Set(3 + index, 1);
    }
}
