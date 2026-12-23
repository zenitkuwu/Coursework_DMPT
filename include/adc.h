#ifndef ADC_H
#define ADC_H

#include <stdint.h>

extern volatile uint16_t adc_raw_value; //Сырое значение АЦП (до фильтра) - для отладки/MCUViewer
extern volatile uint16_t adc_value; //Отфильтрованное значение АЦП

uint16_t ADC_Read_Polling(uint8_t channel);
void ADC_Update(void);

#endif
