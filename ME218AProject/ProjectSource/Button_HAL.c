/****************************************************************************
 Module
     Button_HAL.c
 Description
     Button Hardware Abstraction Layer for ME218A project
 History
 When           Who     What/Why
 -------------- ---     --------
  11/13/26      MS      Started Coding
*****************************************************************************/

#include <xc.h>
#include <stdbool.h>
#include "Button_HAL.h"

void Button_Init(void) {
    // Configure pins as digital inputs
    TRISBbits.TRISB10 = 1;  // Action
    TRISAbits.TRISA2 = 1;   // Mixer
    TRISAbits.TRISA3 = 1;   // Oven
    TRISBbits.TRISB2 = 1;   // Reset
    ANSELBbits.ANSB2 = 0;
}

bool Button_IsPressed(Button_t WhichButton) {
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