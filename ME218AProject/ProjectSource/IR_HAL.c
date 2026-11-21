/****************************************************************************
 Module
   IR_HAL.c

 Description
   Hardware abstraction layer for the fridge door IR sensor.

   Configures the PIC32 GPIO pin connected to the IR sensor
   as a digital input.

   Provides a function to read the sensor output and
   determine whether the fridge door is open.

 History
   When           Who     What/Why
   -------------- ---     --------
   11/14/26       CG      Started Coding
   11/17/26       MS      Merge
   11/20/26       MS      Refactoring
****************************************************************************/

/*----------------------------- Include Files -----------------------------*/

// This module
#include "IR_HAL.h"

// PIC32 Hardware
#include <xc.h>

/*---------------------------- Module Defines ----------------------------*/

#define IR_PIN 4      // IR door sensor connected to RA4

/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
   InitIR

 Description
   Initializes the fridge door IR sensor input.

   Configures PIC32 pin RA4 as an input by setting
   the corresponding TRISA register bit.
****************************************************************************/
void InitIR(void) {
  TRISASET = (1 << IR_PIN);
}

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
bool DoorIsOpen(void) {
  return (PORTA & (1 << IR_PIN)) != 0;
}