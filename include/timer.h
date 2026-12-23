#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>

extern volatile uint16_t servo_pulse_us; //Длительность импульса ШИМ (мкс) - для MCUViewer

void Servo_SetAngle(uint8_t angle);

#endif
