/*
 * valve.h
 *
 *  Created on: Mar 16, 2026
 *      Author: olga
 */

#ifndef VALVE_H_
#define VALVE_H_
#include "stm32f4xx_hal.h"

void Valve_Init(void);
void Valve_1_Set(uint8_t state); // 1 - открыть, 0 - закрыть
void Valve_2_Set(uint8_t state);
void Valve_AllOpen(void);
void Valve_AllClose(void);

#endif
