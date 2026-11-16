/* 
 * File:   Button_HAL.h
 * Author: Michelle
 *
 * Created on November 13, 2026
 */

#ifndef BUTTON_HAL_H
#define	BUTTON_HAL_H

#include <stdbool.h>

typedef enum {
    BUTTON_ACTION,
    BUTTON_MIXER,
    BUTTON_OVEN,
    BUTTON_RESET
} Button_t;

void Button_Init(void);
bool Button_IsPressed(Button_t WhichButton);

#endif /* BUTTON_HAL_H */