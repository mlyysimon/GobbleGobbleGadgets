/* 
 * File:   JOYSTICK_HAL.h
 * Author: Michelle
 *
 * Created on November 13, 2026
 */

#ifndef JOYSTICK_HAL_H
#define	JOYSTICK_HAL_H

#include <stdint.h>

typedef enum {
    JOY_CENTER,
    JOY_UP,
    JOY_LEFT,
    JOY_DOWN,
    JOY_RIGHT
} JoystickDirection_t;

void Joystick_ADCInit(void);
uint16_t Joystick_ReadX(void);
uint16_t Joystick_ReadY(void);

#endif /* JOYSTICK_HAL_H */