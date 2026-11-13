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
    TRISAbits.TRISA2 = 1;
}

// Check if button is pressed (when voltage is low)
bool Button_IsPressed(Button_t WhichButton) {
    switch (WhichButton) {
        case BUTTON_ACTION:
            return (PORTAbits.RA2 == 0);

        default:
            return false;
    }
}