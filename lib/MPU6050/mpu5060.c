/*
 * mpu5060.c
 *
 *  Created on: Mar 24, 2026
 *      Author: olga
 */

#include "mpu5060.h"

// 1. Адрес датчика: 0x68 сдвигаем влево для HAL (получаем 0xD0)
#define MPU6050_ADDR 0xD0

// 2. Ссылка на настройки I2C из главного файла
extern I2C_HandleTypeDef hi2c1;

// --- Функция инициализации (Пробуждение) ---
uint8_t MPU6050_Init(I2C_HandleTypeDef *hi2c) {
    uint8_t check;
    uint8_t Data;

    // Проверяем, на связи ли датчик (регистр 0x75 - WHO_AM_I)
    // Ожидаем ответ 0x68
    HAL_I2C_Mem_Read(hi2c, MPU6050_ADDR, 0x75, 1, &check, 1, 1000);

    if (check == 0x68) {
        // Выводим датчик из спящего режима (регистр 0x6B - Power Management 1)
        // Записываем 0, чтобы включить все сенсоры
        Data = 0x00;
        HAL_I2C_Mem_Write(hi2c, MPU6050_ADDR, 0x6B, 1, &Data, 1, 1000);
        return 0; // Успех
    }
    return 1; // Ошибка: датчик не найден
}

// --- Чтение всех данных (Поток 3) ---
void MPU6050_Read_All(I2C_HandleTypeDef *hi2c, MPU6050_t *DataStruct) {
    uint8_t Rec_Data[14]; // Буфер для 14 байт данных

    // Читаем 14 байт начиная с регистра 0x3B (Accel X High)
    HAL_I2C_Mem_Read(hi2c, MPU6050_ADDR, 0x3B, 1, Rec_Data, 14, 1000);

    // Склеиваем байты в 16-битные RAW значения
    DataStruct->Accel_X_RAW = (int16_t)(Rec_Data[0] << 8 | Rec_Data[1]);
    DataStruct->Accel_Y_RAW = (int16_t)(Rec_Data[2] << 8 | Rec_Data[3]);
    DataStruct->Accel_Z_RAW = (int16_t)(Rec_Data[4] << 8 | Rec_Data[5]);

    DataStruct->Gyro_X_RAW = (int16_t)(Rec_Data[8] << 8 | Rec_Data[9]);
    DataStruct->Gyro_Y_RAW = (int16_t)(Rec_Data[10] << 8 | Rec_Data[11]);
    DataStruct->Gyro_Z_RAW = (int16_t)(Rec_Data[12] << 8 | Rec_Data[13]);

    // Пересчет в реальные физические величины (g)
    // 16384.0 — коэффициент для стандартного режима ускорения 2g
    DataStruct->Ax = DataStruct->Accel_X_RAW / 16384.0;
    DataStruct->Ay = DataStruct->Accel_Y_RAW / 16384.0;
    DataStruct->Az = DataStruct->Accel_Z_RAW / 16384.0;
}
