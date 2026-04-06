/*
 * motor.h
 *
 *  Created on: Mar 4, 2026
 *      Author: olga
 */

#ifndef HARDWARE_MOTOR_MOTOR_H_
#define HARDWARE_MOTOR_MOTOR_H_

#include "stm32f4xx_hal.h"

void Motor_Init(void);
// ПЕРЕИМЕНОВАЛИ: теперь принимает два значения (лево и право)
void Motor_SetSpeeds(int left, int right);

#endif
