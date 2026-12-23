#include "timer.h"
#include "stm32f4xx.h"

#define SERVO_MIN_PULSE  500U  //Импульс для 0 градусов, мкс
#define SERVO_MAX_PULSE  2500U //Импульс для 180 градусов, мкс

volatile uint16_t servo_pulse_us = 0; //Длительность импульса ШИМ (мкс) - для MCUViewer

void Servo_SetAngle(uint8_t angle)
{
    if(angle > 180) angle = 180; //Ограничиваем угол 0...180 градусов

    uint32_t pulse = SERVO_MIN_PULSE + ((uint32_t)angle * (SERVO_MAX_PULSE - SERVO_MIN_PULSE)) / 180;
    servo_pulse_us = (uint16_t)pulse; //Сохраняем длительность импульса - для MCUViewer
    TIM1 -> CCR1 = pulse; //Изменяем длительность импульса на PE9
}
