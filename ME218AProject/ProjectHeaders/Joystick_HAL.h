/****************************************************************************
 Module
   Joystick_HAL.h

 Description
   Public interface for the analog joystick hardware
   abstraction layer.

   Defines joystick direction identifiers and provides
   functions for initializing the PIC32 ADC and reading
   the horizontal and vertical joystick positions.
****************************************************************************/

#ifndef JOYSTICK_HAL_H
#define	JOYSTICK_HAL_H

/*----------------------------- Include Files -----------------------------*/
#include <stdint.h>

/*------------------------------ Public Types -----------------------------*/

// Direction identifiers generated from joystick movement
typedef enum {
    JOY_CENTER,
    JOY_UP,
    JOY_LEFT,
    JOY_DOWN,
    JOY_RIGHT
} JoystickDirection_t;

/*------------------------- Function Prototypes ---------------------------*/
/****************************************************************************
 Function
   Joystick_ADCInit

 Description
   Initializes the PIC32 ADC for joystick input.

   Configures RA0 and RA1 as analog inputs for the
   horizontal and vertical joystick axes.

   Disables automatic channel scanning and configures
   the ADC for manually controlled sampling and conversion.

   Enables the ADC module for subsequent axis readings.

 Notes
   Must be called before Joystick_ReadX or Joystick_ReadY.
****************************************************************************/
void Joystick_ADCInit(void);

/****************************************************************************
 Function
   Joystick_ReadX

 Returns
   uint16_t: ADC reading of the joystick X-axis

 Description
   Reads the horizontal joystick position using ADC channel 0.

   Calls the shared ADC helper to perform sampling
   and conversion.
****************************************************************************/
uint16_t Joystick_ReadX(void);

/****************************************************************************
 Function
   Joystick_ReadY

 Returns
   uint16_t: ADC reading of the joystick Y-axis

 Description
   Reads the vertical joystick position using ADC channel 1.

   Calls the shared ADC helper to perform sampling
   and conversion.
****************************************************************************/
uint16_t Joystick_ReadY(void);

#endif /* JOYSTICK_HAL_H */