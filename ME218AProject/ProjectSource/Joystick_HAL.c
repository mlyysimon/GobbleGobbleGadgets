/****************************************************************************
 Module
   Joystick_HAL.c

 Description
   Hardware abstraction layer for the analog joystick

   Configures the PIC32 ADC to read the joystick's
   horizontal and vertical potentiometer outputs.

   Provides functions for reading each axis using
   manually controlled ADC sampling and conversion.

 History
   When           Who     What/Why
   -------------- ---     --------
   11/13/26       MS      Started Coding
   11/20/26       MS      Refactoring
****************************************************************************/

/*----------------------------- Include Files -----------------------------*/

// This module
#include "Joystick_HAL.h"

// Standard Libraries
#include <stdint.h>

// PIC32 Hardware
#include <xc.h>
#include <cp0defs.h>

/*---------------------------- Module Defines ----------------------------*/

// Core Timer counts per millisecond (40 MHz system clock)
#define CORE_TIMER_COUNTS_PER_MS 20000UL

/*---------------------- Private Function Prototypes ----------------------*/
static uint16_t Joystick_ReadADC(uint8_t channel);

/*------------------------------ Module Code ------------------------------*/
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
void Joystick_ADCInit(void) {
    
    // Configure RA0 (X-axis) as an analog input
    ANSELAbits.ANSA0 = 1;
    TRISAbits.TRISA0 = 1;

    // Configure RA1 (Y-axis) as an analog input
    ANSELAbits.ANSA1 = 1;
    TRISAbits.TRISA1 = 1;

    // Reset ADC control registers before configuring the module
    AD1CON1 = 0;
    AD1CON2 = 0;

    // Configure the ADC conversion clock divider
    AD1CON3 = 0x0002;

    // Select the default ADC input channel
    AD1CHS = 0;

    // Disable automatic ADC channel scanning
    AD1CSSL = 0;

    // Use manual sampling and conversion control
    AD1CON1bits.SSRC = 0b000;

    // Enable ADC
    AD1CON1bits.ON = 1;
}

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
uint16_t Joystick_ReadX(void) {
    return Joystick_ReadADC(0);
}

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
uint16_t Joystick_ReadY(void) {
    return Joystick_ReadADC(1);
}

/****************************************************************************
 Function
   Joystick_ReadADC

 Parameters
   channel: ADC input channel to sample

 Returns
   uint16_t: Digital conversion result from the
             selected ADC channel

 Description
   Selects the requested ADC channel and starts sampling
   the corresponding analog voltage.

   Uses the Core Timer to provide acquisition time before
   manually ending sampling and starting conversion.

   Waits for conversion completion and returns the
   resulting digital value.
****************************************************************************/
static uint16_t Joystick_ReadADC(uint8_t channel) {
    
    // Select the ADC input channel for the requested joystick axis
    AD1CHSbits.CH0SA = channel;

    // Begin sampling the analog input voltage
    AD1CON1bits.SAMP = 1;

    // Allow 1 ms for the ADC sample-and-hold capacitor to acquire the signal
    uint32_t startTime = _CP0_GET_COUNT();
    while ((_CP0_GET_COUNT() - startTime) < CORE_TIMER_COUNTS_PER_MS);

    // End sampling and manually start analog-to-digital conversion
    AD1CON1bits.SAMP = 0;

    // Wait until the ADC conversion has completed
    while (!AD1CON1bits.DONE);

    // Return the converted digital value
    return (uint16_t)ADC1BUF0;
}