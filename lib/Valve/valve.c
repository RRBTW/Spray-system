/*
 * valve.c
 *
 *  Created on: Mar 16, 2026
 *      Author: olga
 */

#include "valve.h"

void Valve_Init(void) {
    Valve_AllClose();
}

void Valve_1_Set(uint8_t state) {
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_5, state ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void Valve_2_Set(uint8_t state) {
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_4, state ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void Valve_AllOpen(void) {
    Valve_1_Set(1);
    Valve_2_Set(1);
}

void Valve_AllClose(void) {
    Valve_1_Set(0);
    Valve_2_Set(0);
}
