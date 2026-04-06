/*
 * flowmeter.c
 *
 *  Created on: Mar 4, 2026
 *      Author: olga
 */

#include "flowmeter.h"

// Переменная-счетчик. volatile нужна, чтобы компилятор не "оптимизировал" её
volatile uint32_t pulse_count = 0;

void FlowMeter_Init(void) {
    pulse_count = 0;
}

// Эта функция СТАНДАРТНАЯ для всех прерываний GPIO
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
    if (GPIO_Pin == GPIO_PIN_0) { // Если импульс пришел именно на PB0
        pulse_count++;
    }
}

float FlowMeter_GetLiters(void) {
    // Коэффициент из документации YF-S301: примерно 1925 импульсов на 1 литр
    return (float)pulse_count / 1260.0f;
}

float FlowMeter_GetRate(void) {
    // Временная логика: возвращаем количество импульсов в секунду
    // Позже мы подставим сюда формулу из паспорта датчика (л/мин)
    static uint32_t last_pulses = 0;
    uint32_t current_pulses = pulse_count;
    uint32_t delta = current_pulses - last_pulses;
    last_pulses = current_pulses;

    // Так как в main.c мы вызываем это раз в 500мс (0.5 сек),
    // чтобы получить частоту (Гц), умножаем разницу на 2.
    // Для датчика YF-S301: Q = Гц / 7.5
    float rate = ((float)delta * 2.0f) / 21.0f;

    return rate;
}
