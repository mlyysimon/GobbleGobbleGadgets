/****************************************************************************
 Module
   TreatService.h

 Description
   Public interface for the treat dispenser state machine.

   Defines the treat dispenser states and provides functions
   to initialize the PWM hardware, initialize the service,
   post events, and process dispensing operations.

   TreatService manages timer-driven servo movement between
   loading and release positions.
****************************************************************************/

#ifndef TREAT_SERVICE_H
#define TREAT_SERVICE_H

/*----------------------------- Include Files -----------------------------*/

#include <stdbool.h>
#include <stdint.h>
#include "ES_Events.h"

/*------------------------------ Public Types -----------------------------*/

// Treat state machine states
typedef enum {
    TREAT_IDLE,                 // Wait for a dispense request from GameService
    TREAT_MOVING_TO_DROP,       // Move servo toward treat drop position
    TREAT_PAUSED_AT_DROP,       // Hold servo at drop position
    TREAT_MOVING_TO_LOAD        // Return servo to loading position
} TreatState_t;

/****************************************************************************
 Function
   Treat_HW_Init

 Returns
   bool: True if PWM configuration succeeds, false otherwise

 Description
   Initializes the PIC32 PWM hardware used to control the
   treat dispenser servo.

   Configures RB11 as a digital output, assigns OC2 to Timer2,
   sets the initial servo pulse width to the load position,
   and maps the PWM output to RB11.

 Notes
   The mixer hardware initialization configures the shared
   PWM timer before this function is called.
****************************************************************************/
bool Treat_HW_Init(void);

/****************************************************************************
 Function
   InitTreatService

 Parameters
   Priority: Service priority assigned by the event framework

 Returns
   bool: True after successful initialization

 Description
   Stores the assigned service priority and initializes
   the treat state machine to TREAT_IDLE.

   Resets the tracked servo position to the loading position
   and prints an initialization message to the debug terminal.
****************************************************************************/
bool InitTreatService(uint8_t Priority);

/****************************************************************************
 Function
   PostTreatService

 Parameters
   ThisEvent: Event to post to the treat service queue

 Returns
   bool: True if successfully queued, false otherwise

 Description
   Posts an event to the treat service's event queue.
****************************************************************************/
bool PostTreatService(ES_Event_t ThisEvent);

/****************************************************************************
 Function
   RunTreatService

 Parameters
   ThisEvent: Event to process

 Returns
   ES_Event_t: ES_NO_EVENT after processing the event

 Description
   Processes events for the treat dispenser state machine.

   Handles dispense requests, timer-driven servo movement
   between loading and release positions, and the pause
   required to dispense a treat.
****************************************************************************/
ES_Event_t RunTreatService(ES_Event_t ThisEvent);

#endif /* TREAT_SERVICE_H */
