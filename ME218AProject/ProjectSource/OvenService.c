
/****************************************************************************
 Module
   OvenService.c

 Description
   State machine managing the oven phase of the cooking game.

   Handles oven button events and timed baking stages,
   transitioning through yellow, green, and red phases.

   Calculates the oven score based on when baking stops
   and reports the result to GameService.

   Supports manual oven shutdown and automatic completion
   when the final baking stage expires.

 History
    When           Who     What/Why
    -------------- ---     --------
    11/16/26       XZ      Start coding
    11/17/26       MS      Merge and edit to fit main code
    11/19/26       MS      Refactoring
****************************************************************************/

/*----------------------------- Include Files -----------------------------*/
// This module
#include "OvenService.h"

// Standard Libraries
#include <stdint.h>
#include <stdbool.h>

// Event & Services Framework
#include "ES_Configure.h"
#include "ES_Framework.h"

// Game Service
#include "GameService.h"

// Hardware
#include "Button_HAL.h"

// Display
#include "KitchenDisplay.h"

// Debugging
#include "dbprintf.h"

/*---------------------------- Module Defines -----------------------------*/

// Baking stage durations (milliseconds)
#define YELLOW_TIME 4000u       // Yellow stage: 4 seconds
#define GREEN_TIME 2000u        // Green stage: 2 seconds
#define RED_TIME 4000u          // Red stage: 4 seconds

/*--------------------------- Module Variables ----------------------------*/

// Event framework and state machine
static uint8_t MyPriority;
static OvenState_t CurrentState;


/*----------------------- Private Function Prototypes ----------------------*/
static void StopOven(void);

/*------------------------------ Module Code ------------------------------*/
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
bool InitOvenService(uint8_t Priority) {

    MyPriority = Priority;
    CurrentState = OVEN_INACTIVE;

    DB_printf("Oven Initialized!\r\n");

    return true;
}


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
bool PostOvenService(ES_Event_t ThisEvent) {
    return ES_PostToService(MyPriority, ThisEvent);
}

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
ES_Event_t RunOvenService(ES_Event_t ThisEvent) {
    ES_Event_t ReturnEvent;
    ReturnEvent.EventType = ES_NO_EVENT; // assuming no errors

    /*----------------------- Global Event Handlers ------------------------*/

    // On reset, stop the oven timer and return to inactive state.
    if (ThisEvent.EventType == ES_MOVE_STATE && ThisEvent.EventParam == OVEN_INACTIVE) {
        ES_Timer_StopTimer(OVEN_TIMER);
        CurrentState = OVEN_INACTIVE;
    }

    /*--------------------------- State Machine ----------------------------*/

    switch (CurrentState) {

        // Oven is inactive until GameService begins oven phase
        case OVEN_INACTIVE:
            switch (ThisEvent.EventType) {

                case ES_MOVE_STATE:

                    // GameService requests the oven phase to begin
                    if (ThisEvent.EventParam == OVEN_WAIT_START) {
                        CurrentState = OVEN_WAIT_START;
                    }
                    break;

                default:
                    break;
            }
            break;

        // Wait for user to press oven button
        case OVEN_WAIT_START:
            switch (ThisEvent.EventType) {

                case ES_BUTTON:

                    // User presses oven button
                    if (ThisEvent.EventParam == BUTTON_OVEN) {

                        // Begin yellow baking stage
                        KitchenDisplay_ShowMessage("Oven State: YELLOW!");
                        CurrentState = OVEN_YELLOW;
                        ES_Timer_InitTimer(OVEN_TIMER, YELLOW_TIME);

                        DB_printf("Oven started: Yellow\r\n");
                    }
                    break;

                default:
                    break;
            }
            break;

        // Yellow baking stage
        case OVEN_YELLOW:
            switch (ThisEvent.EventType) {

                case ES_BUTTON:

                    // User presses oven button during this stage
                    if (ThisEvent.EventParam == BUTTON_OVEN) {

                        // End baking and report the score
                        StopOven();
                        DB_printf("Oven stopped: Yellow\r\n");
                    }
                    break;

                case ES_TIMEOUT:

                    // Yellow stage finished, move to green
                    if (ThisEvent.EventParam == OVEN_TIMER) {
                        KitchenDisplay_ShowMessage("Oven State: GREEN!");
                        CurrentState = OVEN_GREEN;
                        ES_Timer_InitTimer(OVEN_TIMER, GREEN_TIME);

                        DB_printf("Oven: Green\r\n");
                    }
                    break;

                default:
                    break;
            }
            break;
        
        // Green baking stage
        case OVEN_GREEN:
            switch (ThisEvent.EventType) {

                case ES_BUTTON:

                    // User presses oven button during this stage
                    if (ThisEvent.EventParam == BUTTON_OVEN) {

                        // End baking and report the score
                        StopOven();
                        DB_printf("Oven stopped: Green\r\n");
                    }
                    break;

                // Green stage finished, move to red
                case ES_TIMEOUT:

                    if (ThisEvent.EventParam == OVEN_TIMER) {
                        KitchenDisplay_ShowMessage("Oven State: RED!");
                        CurrentState = OVEN_RED;
                        ES_Timer_InitTimer(OVEN_TIMER, RED_TIME);

                        DB_printf("Oven: Red\r\n");
                    }
                    break;

                default:
                    break;
            }

            break;

        // Red baking stage
        case OVEN_RED:
            switch (ThisEvent.EventType) {

                case ES_BUTTON:

                    // User presses oven button during this stage
                    if (ThisEvent.EventParam == BUTTON_OVEN) {

                        // End baking and report the score
                        StopOven();
                        DB_printf("Oven stopped: Red\r\n");
                    }
                    break;

                case ES_TIMEOUT:

                    // Red stage expired; automatically end baking, report score, and go back to main game
                    if (ThisEvent.EventParam == OVEN_TIMER) {
                        StopOven();
                        DB_printf("Oven finished: Red\r\n");
                    }
                    break;

                default:
                    break;
            }
            break;

        default:
            break;
    }

    return ReturnEvent;
}

/*---------------------------- Private Helpers ----------------------------*/
/****************************************************************************
 Function
   StopOven

 Description
   Stops the oven timer and calculates the score based on
   the current baking stage.

   Posts the oven score to GameService and returns the
   oven state machine to OVEN_INACTIVE.
****************************************************************************/
static void StopOven(void) {

    // Stop oven timer
    ES_Timer_StopTimer(OVEN_TIMER);

    // Calculate the score based on the state the oven was stopped
    uint8_t score = 0;
    switch (CurrentState) {
        case OVEN_YELLOW:
            score = 2;
            break;

        case OVEN_GREEN:
            score = 20;
            break;

        case OVEN_RED:
            score = 200;
            break;

        default:
            break;
    }

    // Report oven score to GameService
    ES_Event_t GameEvent;
    GameEvent.EventType = ES_SCORE;
    GameEvent.EventParam = score;
    PostGameService(GameEvent);

    // Return oven to inactive state
    CurrentState = OVEN_INACTIVE;
}

/*------------------------------ End of file ------------------------------*/
