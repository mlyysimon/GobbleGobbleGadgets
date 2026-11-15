#include <xc.h>
#include "Button_HAL.h"


static volatile uint32_t * const PortRegisters[NUM_BUTTONS] = { &PORTB, &PORTB, &PORTA, &PORTA };
static volatile uint32_t * const setTRISRegisters[NUM_BUTTONS] = { &TRISBSET, &TRISBSET, &TRISASET, &TRISASET };
static volatile uint32_t * const clrANSELRegisters[NUM_BUTTONS] = { &ANSELBCLR, &ANSELBCLR, &ANSELACLR, &ANSELACLR };



static volatile uint32_t const bitMasks[NUM_BUTTONS] = {1<<10, 1<<2, 1<<2, 1<<3};




// initialize the button pins as inputs and disable analog functionality
void InitButtons(void) {
    // Set the button pins as inputs and disable analog functionality
    for (int i = 0; i < NUM_BUTTONS; i++) {
        *setTRISRegisters[i] = bitMasks[i];  // set as input
        *clrANSELRegisters[i] = bitMasks[i]; // disable analog

    }
    
}

// if a specific button is pressed
bool ButtonIsPressed(Button_t b) {
    if (b < 0 || b >= NUM_BUTTONS) {
        return false; // Invalid button index
    }
    else{
        return (*PortRegisters[b] & bitMasks[b]) == 0;
    }
}