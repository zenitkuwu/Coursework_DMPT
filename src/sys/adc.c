#include "adc.h"
#include "stm32f4xx.h"

volatile uint16_t adc_raw_value = 0; //Сырое значение АЦП (до фильтра)
volatile uint16_t adc_value = 0; //Отфильтрованное значение АЦП
static uint8_t adc_first_sample = 1; //Флаг первого измерения

uint16_t ADC_Read_Polling(uint8_t channel)
{
    //Выбор канала, который будет читаться
    MODIFY_REG(ADC1 -> SQR3, ADC_SQR3_SQ1_Msk, ((uint32_t)channel << ADC_SQR3_SQ1_Pos));
    //Запуск преобразования
    SET_BIT(ADC1 -> CR2, ADC_CR2_SWSTART);
    //Ожидание окончания преобразования
    while(READ_BIT(ADC1 -> SR, ADC_SR_EOC) == 0);
    //Чтение результата
    return READ_REG(ADC1 -> DR);
}

void ADC_Update(void)
{
    uint16_t new_value = ADC_Read_Polling(0); //Читаем канал 0 (PA0 - потенциометр)
    adc_raw_value = new_value; //Сохраняем сырое значение

    if(adc_first_sample) //Первое измерение записываем без фильтрации
    {
        adc_value = new_value;
        adc_first_sample = 0;
    }
    else //Далее используем простой фильтр (экспоненциальное усреднение)
    {
        adc_value = (uint16_t)((7 * adc_value + new_value) / 8);
    }
}
