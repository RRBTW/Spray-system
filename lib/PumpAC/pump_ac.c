/*
 * pump_ac.c
 *
 *  Created on: Mar 13, 2026
 *      Author: olga
 */


#include "pump_ac.h"

void PumpAC_Start(void) {
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_11, GPIO_PIN_SET);
}

void PumpAC_Stop(void) {
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_11, GPIO_PIN_RESET);
}
