/****************************************************************************
 Module
   IR_HAL.h

 Description
   Public interface for the fridge door IR sensor
   hardware abstraction layer.

   Provides functions to initialize the sensor's GPIO
   input and read the current fridge door state.

   Uses an active-high signal to indicate an open door.
****************************************************************************/

#ifndef IR_HAL_H
#define IR_HAL_H

/*----------------------------- Include Files -----------------------------*/
#include <stdbool.h>

/*------------------------- Function Prototypes ---------------------------*/
/****************************************************************************
 Function
   InitIR

 Description
   Initializes the fridge door IR sensor input.

   Configures PIC32 pin RA4 as an input by setting
   the corresponding TRISA register bit.
****************************************************************************/
void InitIR(void);

/****************************************************************************
 Function
   DoorIsOpen

 Returns
   bool: True if the IR sensor input is high,
         false if the input is low

 Description
   Reads the digital output of the fridge door IR sensor.

   Returns the logic level of RA4, interpreting a high
   signal as an open fridge door.
****************************************************************************/
bool DoorIsOpen(void);

#endif /* IR_HAL_H */