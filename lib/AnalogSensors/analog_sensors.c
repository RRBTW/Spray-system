/*
 * analog_sensors.c
 *
 *  Created on: Mar 4, 2026
 *      Author: olga
 */

#include "analog_sensors.h"

extern ADC_HandleTypeDef hadc1;

void Sensors_Init(void) {
    HAL_ADC_Start(&hadc1);
}

uint32_t ADC_Read_Internal(uint32_t channel) {
    ADC_ChannelConfTypeDef sConfig = {0};
    sConfig.Channel = channel;
    sConfig.Rank = 1;
    sConfig.SamplingTime = ADC_SAMPLETIME_3CYCLES;
    HAL_ADC_ConfigChannel(&hadc1, &sConfig);
    HAL_ADC_Start(&hadc1);
    HAL_ADC_PollForConversion(&hadc1, 10);
    uint32_t val = HAL_ADC_GetValue(&hadc1);
    HAL_ADC_Stop(&hadc1);
    return val;
}

float Get_Current_Left(void) {
    uint32_t raw = ADC_Read_Internal(ADC_CHANNEL_1);
    float v_adc     = raw * 3.3f / 4095.0f;   // напряжение на АЦП
    float v_sensor  = v_adc / 0.405f;          // реальное напряжение датчика
    return (v_sensor - 2.5f) / 0.040f;         // ток: sensitivity=40мВ/А
}

float Get_Current_Right(void) {
    uint32_t raw = ADC_Read_Internal(ADC_CHANNEL_2);
    return ((raw * 3.3f / 4095.0f) - 1.65f) / 0.04f;
}

float Get_Pressure_Bar(void) {
    // 1. Читаем значение АЦП (0...4095)
    uint32_t adc_val = HAL_ADC_GetValue(&hadc1);

    // 2. Переводим АЦП в вольты (на пине PA3)
    float voltage = (adc_val * 3.3f) / 4095.0f;

    // 3. Вычисляем ток в миллиамперах (I = V / R)
    float current_ma = (voltage / 150.0f) * 1000.0f;

    // 4. Пересчитываем мА в Бары.
    // Предположим, твой датчик на 10 Бар (проверь надпись на датчике!)
    float max_pressure = 10.0f;

    // Формула для 4-20мА:
    float pressure = (current_ma - 4.0f) * (max_pressure / 16.0f);

    // Убираем отрицательные значения и шум
    if (pressure < 0.05f) pressure = 0.0f;

    return pressure;
}
