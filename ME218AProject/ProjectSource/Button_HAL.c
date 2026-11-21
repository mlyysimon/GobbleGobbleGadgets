/****************************************************************************
 Module
   Button_HAL.c

 Description
   Hardware abstraction layer for the four pushbuttons.

   Configures the action, mixer, oven, and reset buttons
   as digital inputs.

   Provides a function to read each button's state using
   active-low logic.

 History
   When           Who     What/Why
   -------------- ---     --------
   11/13/26       MS      Started Coding
   11/20/26       MS      Refactoring
****************************************************************************/

/*----------------------------- Include Files -----------------------------*/

// This module
#include "Button_HAL.h"

// Standard Libraries
#include <stdbool.h>

// PIC32 Hardware
#include <xc.h>

/*----------------------------- Module Code -------------------------------*/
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
void Button_Init(void) {

    // Configure the four button pins as inputs
    TRISBbits.TRISB10 = 1;  // Action
    TRISAbits.TRISA2 = 1;   // Mixer
    TRISAbits.TRISA3 = 1;   // Oven
    TRISBbits.TRISB2 = 1;   // Reset

    // Disable analog functionality on the reset button pin (others not analog-capable)
    ANSELBbits.ANSB2 = 0;
}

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
bool Button_IsPressed(Button_t WhichButton) {
    
    // Return the active-low state of the requested button
    switch (WhichButton) {
        case BUTTON_ACTION:
            return (PORTBbits.RB10 == 0);
            break;

        case BUTTON_MIXER:
            return (PORTAbits.RA2 == 0);
            break;
        
        case BUTTON_OVEN:
            return (PORTAbits.RA3 == 0);

        case BUTTON_RESET:
            return (PORTBbits.RB2 == 0);

        default:
            return false;
    }
}