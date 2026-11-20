/****************************************************************************
 Module
   MixerService.h

 Description
   Public interface for the mixer state machine.

   Defines the mixer states and provides functions to initialize
   the mixer hardware, initialize the service, post events,
   and process events.

   MixerService manages servo activation, timed mixing,
   and completion of the mixer phase.
****************************************************************************/

#ifndef MIXER_SERVICE_H
#define MIXER_SERVICE_H

/*----------------------------- Include Files -----------------------------*/

#include <stdbool.h>
#include <stdint.h>
#include "ES_Events.h"

/*------------------------------ Public Types -----------------------------*/

// Mixer state machine states
typedef enum {
    MIXER_INACTIVE,         // Mixer inactive: waiting for GameService to activate mixer phase
    MIXER_WAIT_START,       // Wait for user to press the mixer button
    MIXER_SPINNING          // Mixer servo spins until mixing timer expires
} MixerState_t;

/*------------------------- Function Prototypes ---------------------------*/
/****************************************************************************
 Function
   Servo_HW_Init

 Description
   Initializes the PIC32 PWM hardware used to control the mixer servo.

   Configures RB3 as a digital output, initializes the PWM hardware,
   assigns OC1 to Timer2, and maps the PWM signal to RB3.

   Sets the initial servo pulse width to the neutral value.

 Notes
   Called during hardware initialization before the event
   framework begins processing events.
****************************************************************************/
void Servo_HW_Init(void);

/****************************************************************************
 Function
   InitMixerService

 Parameters
   Priority: Service priority assigned by the event framework

 Returns
   bool: True after successful initialization

 Description
   Stores the assigned service priority and initializes the
   mixer state machine to MIXER_INACTIVE.

   Prints an initialization message to the debug terminal.
****************************************************************************/
bool InitMixerService(uint8_t Priority);

/****************************************************************************
 Function
   PostMixerService

 Parameters
   ThisEvent: Event to post to the mixer service queue

 Returns
   bool: True if successfully queued, false otherwise

 Description
   Posts an event to the mixer service's event queue.
****************************************************************************/
bool PostMixerService(ES_Event_t ThisEvent);

/****************************************************************************
 Function
   RunMixerService

 Parameters
   ThisEvent: Event to process

 Returns
   ES_Event_t: ES_NO_EVENT after processing the event

 Description
   Processes events for the mixer state machine.

   Handles mixer activation, button input, timed servo
   operation, and reset requests.

   Stops the servo when mixing completes and posts an event
   to GameService to begin the oven phase.

   Global reset handling occurs before state-specific processing.
****************************************************************************/
ES_Event_t RunMixerService(ES_Event_t ThisEvent);

#endif /* MIXER_SERVICE_H */
