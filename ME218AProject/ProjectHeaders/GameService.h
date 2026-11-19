/****************************************************************************
 Module
   GameService.h

 Description
   Public interface for the main cooking game service.

   Defines the main game states and provides functions to initialize,
   post events to, and run the main game state machine.

   GameService coordinates the fridge, mixer, oven, and results
   phases while delegating individual cooking operations to
   their respective subsystem services.
****************************************************************************/
#ifndef GAME_SERVICE_H
#define GAME_SERVICE_H

/*----------------------------- Include Files -----------------------------*/
#include <stdint.h>
#include <stdbool.h>
#include "ES_Events.h"

/*------------------------------ Public Types -----------------------------*/

// Main game states
typedef enum {
    GAME_INIT,      // Welcome screen, waits for user to start
    GAME_START,     // Introduction sequence
    GAME_FRIDGE,    // Ingredient selection & quantities in fridge subservice
    GAME_MIXER,     // Mixing ingredients in mixer subservice
    GAME_OVEN,      // Baking in oven subservice
    GAME_RESULTS,   // Score evaluation, feedback, and treat dispensing
    GAME_RESET      // Interrupted gameplay; wait to complete reset
} GameState_t;

/*--------------------------- Function Prototypes --------------------------*/

/****************************************************************************
 Function
    InitGameService

 Parameters
    Priority: Service priority assigned by the event framework

 Returns
    bool: True if the initialization event was successfully posted,
        false otherwise

 Description
    Initializes the main game state machine by setting GAME_INIT
    as the initial state and clearing the introduction index,
    game scores, and elapsed game time.

    Stores the assigned service priority, clears the debug
    terminal, and posts ES_INIT to begin processing.

 Notes
    Hardware initialization is handled separately before the
    event framework starts.
****************************************************************************/
bool InitGameService(uint8_t Priority);

/****************************************************************************
 Function
    PostGameService

 Parameters
    ES_Event_t ThisEvent, the event to post to the game service queue

 Returns
    bool: True if successfully queued, false otherwise

 Description
    Posts an event to the main game service's event queue.
****************************************************************************/
bool PostGameService(ES_Event_t ThisEvent);

/****************************************************************************
 Function
    RunGameService

 Parameters
   ES_Event_t ThisEvent, the event to process

 Returns
   ES_Event_t ES_NO_EVENT, after processing the event

 Description
   Processes events for the main game state machine.

   Coordinates game progression, inactivity detection, elapsed
   game time, subsystem transitions, scoring, and reset behavior.

   Global event handling occurs before state-specific processing.
****************************************************************************/
ES_Event_t RunGameService(ES_Event_t ThisEvent);

#endif /* GAME_SERVICE_H */
