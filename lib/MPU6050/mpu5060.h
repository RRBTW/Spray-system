/*
 * mpu5060.h
 *
 *  Created on: Mar 24, 2026
 *      Author: olga
 */

#ifndef HARDWARE_MPU6050_MPU5060_H_
#define HARDWARE_MPU6050_MPU5060_H_

#include "stm32f4xx_hal.h"

typedef struct {
    int16_t Accel_X_RAW, Accel_Y_RAW, Accel_Z_RAW;
    double Ax, Ay, Az;
    int16_t Gyro_X_RAW, Gyro_Y_RAW, Gyro_Z_RAW;
} MPU6050_t;

uint8_t MPU6050_Init(I2C_HandleTypeDef *hi2c);
void MPU6050_Read_All(I2C_HandleTypeDef *hi2c, MPU6050_t *DataStruct);

#endif
