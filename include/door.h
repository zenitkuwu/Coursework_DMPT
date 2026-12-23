#ifndef DOOR_H
#define DOOR_H

#include <stdint.h>

typedef enum
{
    MODE_AUTOMATIC = 0, //Автоматический режим
    MODE_ALWAYS_OPEN,   //Постоянно открытая дверь
    MODE_ENERGY_SAVE    //Энергосберегающий режим
} DoorMode;

extern volatile uint32_t door_open_time; //Время удержания двери (мс) - для MCUViewer
extern volatile uint8_t door_current_angle; //Текущий абсолютный угол двери (0...180)
extern volatile uint8_t door_target_angle; //Целевой абсолютный угол двери
extern volatile uint8_t door_enabled; //1 - автоматика включена, 0 - выключена
extern volatile DoorMode door_mode; //Текущий режим работы
extern volatile uint8_t door_pir_state; //Состояние PIR-датчика - для MCUViewer

void Door_Init(void);
void Door_Update(void);

#endif
