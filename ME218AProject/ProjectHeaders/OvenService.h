/****************************************************************************
 Module
   OvenService.h

 Description
   Public interface for the oven state machine.

   Defines the oven states and provides functions to initialize,
   post events to, and run the oven service.

   OvenService manages timed baking stages, oven button input,
   and scoring during the oven phase of the cooking game.
****************************************************************************/

#ifndef OVEN_SERVICE_H
#define OVEN_SERVICE_H

/*----------------------------- Include Files -----------------------------*/

#include <stdbool.h>
#include <stdint.h>
#include "ES_Events.h"

/*------------------------------ Public Types -----------------------------*/

// Oven state machine states
typedef enum {
    OVEN_INACTIVE,          // Oven inactive: waiting for GameService to activate oven phase
    OVEN_WAIT_START,        // Wait for user to press oven button
    OVEN_YELLOW,            // Yellow baking stage (4 seconds)
    OVEN_GREEN,             // Green baking stage (2 seconds)
    OVEN_RED                // Red baking stage (4 seconds)
} OvenState_t;

/*------------------------- Function Prototypes ---------------------------*/
/****************************************************************************
 Function
   InitOvenService

 Parameters
   Priority: Service priority assigned by the event framework

 Returns
   bool: True after successful initialization

 Description
   Stores the assigned service priority and initializes the
   oven state machine to OVEN_INACTIVE.

   Prints an initialization message to the debug terminal.
****************************************************************************/
bool InitOvenService(uint8_t Priority);

/****************************************************************************
 Function
   PostOvenService

 Parameters
   ThisEvent: Event to post to the oven service queue

 Returns
   bool: True if successfully queued, false otherwise

 Description
   Posts an event to the oven service's event queue.
****************************************************************************/
bool PostOvenService(ES_Event_t ThisEvent);

/****************************************************************************
 Function
   RunOvenService

 Parameters
   ThisEvent: Event to process

 Returns
   ES_Event_t: ES_NO_EVENT after processing the event

 Description
   Processes events for the oven state machine.

   Handles oven activation, button input, and timed transitions
   between the yellow, green, and red baking stages.

   Ends baking when the oven button is pressed or the final
   baking timer expires, and reports the resulting score
   to GameService.

   Global reset handling occurs before state-specific processing.
****************************************************************************/
ES_Event_t RunOvenService(ES_Event_t ThisEvent);

#endif /* OVEN_SERVICE_H */
