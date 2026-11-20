/****************************************************************************
 Module
   FridgeService.h

 Description
   Public interface for the fridge state machine.

   Defines the fridge states and provides functions to initialize,
   post events to, and run the fridge service.

   FridgeService manages ingredient selection, quantity adjustment,
   and scoring during the fridge phase of the cooking game.
****************************************************************************/

#ifndef FRIDGE_SERVICE_H
#define FRIDGE_SERVICE_H

/*----------------------------- Include Files -----------------------------*/
#include <stdint.h>
#include <stdbool.h>
#include "ES_Events.h"

/*------------------------------ Public Types -----------------------------*/

// Fridge state machine states
typedef enum {
    FRIDGE_INACTIVE,                // Fridge inactive: wait for GameService to activate fridge phase
    FRIDGE_WAIT_OPEN,               // Waiting for fridge door to open
    FRIDGE_SELECT_INGREDIENT,       // Navigate and select ingredients
    FRIDGE_SELECT_QUANTITY,         // Adjust the selected ingredient quantity
    FRIDGE_CHOICE,                  // Choosing to continue selecting ingredients or finish
    FRIDGE_WAIT_CLOSE               // Wait for door closure to complete fridge phase
} FridgeState_t;

/*------------------------- Function Prototypes ---------------------------*/
/****************************************************************************
 Function
   InitFridgeService

 Parameters
   Priority: Service priority assigned by the event framework

 Returns
   bool: True after successful initialization

 Description
   Stores the assigned service priority and initializes the
   fridge state machine to FRIDGE_INACTIVE.

   Prints an initialization message to the debug terminal.

 Notes
   Ingredient selection parameters and the fridge display
   are initialized when the fridge phase begins.
****************************************************************************/
bool InitFridgeService(uint8_t Priority);

/****************************************************************************
 Function
   PostFridgeService

 Parameters
   ThisEvent: Event to post to the fridge service queue

 Returns
   bool: True if successfully queued, false otherwise

 Description
   Posts an event to the fridge service's event queue.
****************************************************************************/
bool PostFridgeService(ES_Event_t ThisEvent);

/****************************************************************************
 Function
   RunFridgeService

 Parameters
   ThisEvent: Event to process

 Returns
   ES_Event_t: ES_NO_EVENT after processing the event

 Description
   Processes incoming events for the fridge state machine.

   Handles fridge door detection, ingredient navigation,
   quantity adjustment, purchase confirmation, and scoring.

   Updates the fridge and kitchen displays as needed and
   communicates player activity, scoring, and completion
   events to GameService.

   Global event handling occurs before state-specific processing.
****************************************************************************/
ES_Event_t RunFridgeService(ES_Event_t ThisEvent);

#endif /* FRIDGE_SERVICE_H */