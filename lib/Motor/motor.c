/*
 * motor.c
 *
 *  Created on: Mar 4, 2026
 *      Author: olga
 */

#include "motor.h"
extern TIM_HandleTypeDef htim4;

void Motor_Init(void) {
    HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1); // PD12
    HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_2); // PD13
}

void Motor_SetSpeeds(int left, int right) {
    if (left > 1000) { left = 1000; }
    if (left < 0)    { left = 0; }

    if (right > 1000) { right = 1000; }
    if (right < 0)    { right = 0; }

    __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, left);
    __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_2, right);
}
