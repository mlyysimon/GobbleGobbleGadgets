/* 
 * File:   JOYSTICK_HAL.h
 * Author: Michelle
 *
 * Created on November 13, 2026
 */

#ifndef JOYSTICK_HAL_H
#define	JOYSTICK_HAL_H

#include <stdint.h>

void Joystick_ADCInit(void);
uint16_t Joystick_ReadX(void);
uint16_t Joystick_ReadY(void);

#endif /* JOYSTICK_HAL_H */