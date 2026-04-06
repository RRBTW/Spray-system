/*
 * level.c
 *
 *  Created on: Mar 4, 2026
 *      Author: olga
 */

#include "level.h"

uint8_t Level_IsFull(void) {
    // Обычно поплавок размыкается или замыкается.
    // Если датчик при заполнении замыкается на землю (GND):
    if (HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_2) == GPIO_PIN_RESET) {
        return 1; // Заполнено
    }
    return 0; // Пусто
}
