/*
 * analog_sensors.h
 *
 *  Created on: Mar 4, 2026
 *      Author: olga
 */

#ifndef ANALOG_SENSORS_H_
#define ANALOG_SENSORS_H_

#include "stm32f4xx_hal.h"

void Sensors_Init(void);
float Get_Current_Left(void);
float Get_Current_Right(void);
float Get_Pressure_Bar(void);

#endif
