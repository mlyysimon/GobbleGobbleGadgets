/****************************************************************************
 Module
     Joystick_HAL.c
 Description
     Joystick Hardware Abstraction Layer for ME218A project
 History
 When           Who     What/Why
 -------------- ---     --------
  11/13/26      MS      Started Coding
*****************************************************************************/

#include <xc.h>
#include <stdint.h>
#include <cp0defs.h>
#include "Joystick_HAL.h"

#define CORE_TIMER_COUNTS_PER_MS 20000UL

static uint16_t Joystick_ReadADC(uint8_t channel);

void Joystick_ADCInit(void) {
    // Configure RA0 and RA1 as analog inputs
    ANSELAbits.ANSA0 = 1;
    TRISAbits.TRISA0 = 1;

    ANSELAbits.ANSA1 = 1;
    TRISAbits.TRISA1 = 1;

    // Configure ADC
    AD1CON1 = 0; // ADC Module is off
    AD1CON2 = 0; // disables channel scanning
    AD1CON3 = 0x0002; // sets ADC conversion clock divider
    AD1CHS = 0; // Sets ADC channel-selection to default (Channel 0)
    AD1CSSL = 0; // Disable channel scan selection

    // Manually kick of conversion when setting SAMP to 0
    AD1CON1bits.SSRC = 0b000;

    // Enable ADC
    AD1CON1bits.ON = 1; // ADC module is on
}

uint16_t Joystick_ReadX(void) {
    return Joystick_ReadADC(0);
}

uint16_t Joystick_ReadY(void) {
    return Joystick_ReadADC(1);
}

static uint16_t Joystick_ReadADC(uint8_t channel) {
    // Select ADC channel
    AD1CHSbits.CH0SA = channel;

    // Start sampling
    AD1CON1bits.SAMP = 1;

    // Allow acquisition time
    uint32_t startTime = _CP0_GET_COUNT();
    while ((_CP0_GET_COUNT() - startTime) < CORE_TIMER_COUNTS_PER_MS);

    // Stop sampling and begin conversion
    AD1CON1bits.SAMP = 0;

    // Wait for conversion completion
    while (!AD1CON1bits.DONE);

    return (uint16_t)ADC1BUF0;
}