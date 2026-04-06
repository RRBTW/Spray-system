/*
 * flowmeter.h
 *
 *  Created on: Mar 4, 2026
 *      Author: olga
 */

#ifndef HARDWARE_FLOWMETER_FLOWMETER_H_  // Если файл еще не был прочитан компилятором...
#define HARDWARE_FLOWMETER_FLOWMETER_H_  // ...пометить его как "прочитанный" (защита от повторов)

#include "stm32f4xx_hal.h"  // Подключаем базу STM32, чтобы файл знал типы данных (uint32_t и т.д.)

// --- Объявления функций ---

void FlowMeter_Init(void);      // Подготовка счетчика к работе
float FlowMeter_GetLiters(void); // Функция, которая вернет общий объем воды в литрах
float FlowMeter_GetRate(void);   // Функция, которая вернет текущую скорость потока (л/мин)

#endif /* HARDWARE_FLOWMETER_FLOWMETER_H_ */
