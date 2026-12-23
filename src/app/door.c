#include "door.h"
#include "settings.h"
#include "system.h"
#include "timer.h"
#include "stm32f4xx.h"

#define DOOR_CLOSED_ANGLE 0U //Закрытое положение двери

volatile uint32_t door_open_time = 0; //Время удержания двери открытой (мс), для MCUViewer
volatile uint8_t door_current_angle = DOOR_CLOSED_ANGLE; //Текущий угол двери
volatile uint8_t door_target_angle = DOOR_CLOSED_ANGLE; //Целевой угол двери
volatile uint8_t door_enabled = 1; //Автоматика включена
volatile DoorMode door_mode = MODE_AUTOMATIC; //Текущий режим работы
volatile uint8_t door_pir_state = 0; //Состояние PIR-датчика - для MCUViewer

static uint32_t last_motion_time = 0; //Время последнего шага сервопривода
static uint32_t hold_start_time = 0; //Время полного открытия двери
static uint8_t hold_timer_active = 0; //Флаг отсчета времени удержания
static uint8_t pir_previous_state = 0; //Предыдущее состояние PIR-датчика

static const uint8_t speed_step[3] = {1, 2, 4}; //Шаг изменения угла за 20 мс

void Door_Init(void)
{
    door_current_angle = DOOR_CLOSED_ANGLE; //Начальный угол - закрыто
    door_target_angle = DOOR_CLOSED_ANGLE; //Целевой угол - закрыто
    Servo_SetAngle(door_current_angle); //Устанавливаем сервопривод в начальное положение
    last_motion_time = GlobalTickCount;
    hold_start_time = GlobalTickCount;
    hold_timer_active = 0;
    door_open_time = 0;
    door_pir_state = 0;
    pir_previous_state = 0;
}

void Door_Update(void)
{
    uint32_t tick = GlobalTickCount;
    uint8_t pir_state = (READ_BIT(GPIOF -> IDR, GPIO_IDR_ID13) != 0); //Состояние PIR-датчика
    door_pir_state = pir_state; //Состояние PIR-датчика - для MCUViewer
    uint8_t pir_rising = (pir_state != 0 && pir_previous_state == 0); //Появление нового посетителя
    uint8_t open_angle = settings.open_angle; //Угол открытия из настроек (105/120/180)
    uint32_t hold_limit;

    if(door_mode == MODE_ENERGY_SAVE) hold_limit = settings.energy_hold_time; //Время удержания энергосберегающего режима
    else hold_limit = settings.hold_time; //Время удержания автоматического режима

    if(!door_enabled) //Автоматика выключена - дверь не двигается
    {
        pir_previous_state = pir_state;
        return;
    }

    if(pir_rising && door_mode != MODE_ALWAYS_OPEN) //Обнаружен посетитель
    {
        door_target_angle = open_angle; //Открываем дверь на заданный угол
        hold_timer_active = 0; //Отсчет удержания начнется после полного открытия
        door_open_time = 0;
    }

    if(door_mode == MODE_ALWAYS_OPEN) //Дверь постоянно открыта
    {
        door_target_angle = open_angle;
    }

    if(door_current_angle == open_angle && door_target_angle == open_angle) //Дверь полностью открыта
    {
        if(!hold_timer_active) //Запускаем отсчет с момента полного открытия
        {
            hold_timer_active = 1;
            hold_start_time = tick;
        }

        uint32_t elapsed = tick - hold_start_time; //Сколько дверь удерживается открытой
        if(elapsed < hold_limit) door_open_time = elapsed;
        else door_open_time = hold_limit;

        if(door_mode != MODE_ALWAYS_OPEN && elapsed >= hold_limit) //Время удержания истекло
        {
            door_target_angle = DOOR_CLOSED_ANGLE; //Закрываем дверь
            hold_timer_active = 0;
        }
    }
    else if(door_current_angle == DOOR_CLOSED_ANGLE) //Дверь полностью закрыта
    {
        door_open_time = 0;
        hold_timer_active = 0;
    }

    if((uint32_t)(tick - last_motion_time) >= 20U) //Меняем угол каждые 20 мс
    {
        last_motion_time = tick;

        if(door_current_angle < door_target_angle) //Открываем дверь
        {
            uint8_t step = speed_step[settings.speed_index];
            if(door_current_angle + step > door_target_angle) door_current_angle = door_target_angle;
            else door_current_angle = door_current_angle + step;
            Servo_SetAngle(door_current_angle);
        }
        else if(door_current_angle > door_target_angle) //Закрываем дверь
        {
            uint8_t step = speed_step[settings.speed_index];
            if(door_current_angle - step < door_target_angle) door_current_angle = door_target_angle;
            else door_current_angle = door_current_angle - step;
            Servo_SetAngle(door_current_angle);
        }
    }

    pir_previous_state = pir_state; //Запоминаем состояние датчика
}
