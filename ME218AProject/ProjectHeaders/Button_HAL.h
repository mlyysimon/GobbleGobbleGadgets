/****************************************************************************
 Module
   Button_HAL.h

 Description
   Public interface for the pushbutton hardware abstraction layer.

   Defines identifiers for the four physical buttons and
   provides functions for GPIO initialization and reading
   button states.

   Uses active-low button logic.
****************************************************************************/

#ifndef BUTTON_HAL_H
#define	BUTTON_HAL_H

/*----------------------------- Include Files -----------------------------*/
#include <stdbool.h>

/*------------------------------ Public Types -----------------------------*/

// Identifiers for the four physical pushbuttons
typedef enum {
    BUTTON_ACTION,   // Start and confirmation button (RB10)
    BUTTON_MIXER,    // Mixer activation button (RA2)
    BUTTON_OVEN,     // Oven activation button (RA3)
    BUTTON_RESET     // Game reset button (RB2)
} Button_t;

/*------------------------- Function Prototypes ---------------------------*/
/****************************************************************************
 Function
   Button_Init

 Description
   Initializes the four pushbutton GPIO inputs.

   Configures RB10 for the action button, RA2 for the
   mixer button, RA3 for the oven button, and RB2 for
   the reset button.

   Disables analog functionality on RB2 to allow
   digital input readings.

 Notes
   Assumes the pushbuttons use active-low logic.
****************************************************************************/
void Button_Init(void);

/****************************************************************************
 Function
   Button_IsPressed

 Parameters
   WhichButton: Button identifier to read

 Returns
   bool: True if the selected button is pressed,
         false if released or the identifier is invalid

 Description
   Reads the digital input state of the specified button.

   Uses active-low logic, where a low GPIO input indicates
   a pressed button and a high input indicates release.

   Supports the action, mixer, oven, and reset buttons.
****************************************************************************/
bool Button_IsPressed(Button_t WhichButton);

#endif /* BUTTON_HAL_H */