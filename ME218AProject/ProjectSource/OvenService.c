
/****************************************************************************
 Module
   OvenService.c

 Description
   This is the Oven sub-service for the ME218A Project

 Notes

 History
 When           Who     What/Why
 -------------- ---     --------
 11/17/26      MS      Start coding
****************************************************************************/

/*----------------------------- Include Files -----------------------------*/
// This module
#include "../ProjectHeaders/GameService.h"
#include "../ProjectHeaders/OvenService.h"

// Hardware
#include <stdint.h>
#include <stdbool.h>

// Event & Services Framework
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "ES_Timers.h"
#include "dbprintf.h"
#include "../Button_HAL.h"
#include "../KitchenDisplay.h";

/*---------------------------- Module Defines -----------------------------*/
#define OVEN_BUTTON BUTTON_OVEN
#define YELLOW_TIME 3000u
#define GREEN_TIME 3000u          // 3 seconds per cooking stage
#define RED_TIME 3000u

/*--------------------------- Module Variables ----------------------------*/
// module level Priority variable
static uint8_t MyPriority;
static OvenState_t CurrentState;

//Private Function Prototypes
static void StopOven(void);

/*------------------------------ Module Code ------------------------------*/

/****************************************************************************
 Function
   InitOvenService

 Description
   Initializes the oven state machine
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

 Description
   Posts an event to the oven service queue
****************************************************************************/
bool PostOvenService(ES_Event_t ThisEvent) {
    return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
   RunOvenService

 Description
   Runs the oven state machine
****************************************************************************/
ES_Event_t RunOvenService(ES_Event_t ThisEvent) {

    ES_Event_t ReturnEvent;
    ReturnEvent.EventType = ES_NO_EVENT; // assume no errors

    // if received instruction to reset, return oven to inactive state
    if (ThisEvent.EventType == ES_MOVE_STATE && ThisEvent.EventParam == OVEN_INACTIVE) {
        ES_Timer_StopTimer(OVEN_TIMER);
        CurrentState = OVEN_INACTIVE;
        return ReturnEvent;
    }

    switch (CurrentState) {

        case OVEN_INACTIVE:
            switch (ThisEvent.EventType) {

                case ES_MOVE_STATE:
                    DB_printf("Starting Oven Wait\r\n");
                    // from main game state, ready to start oven
                    if (ThisEvent.EventParam == OVEN_WAIT_START) {
                        CurrentState = OVEN_WAIT_START;
                    }
                    break;

                default:
                    break;
            }

            break;

        case OVEN_WAIT_START:
            DB_printf("Waiting for button\r\n");
            switch (ThisEvent.EventType) {

                // User presses oven button to start baking
                case ES_BUTTON:
                    if (ThisEvent.EventParam == OVEN_BUTTON) {
                        DB_printf("Got button\r\n");
                        KitchenDisplay_ShowMessage("YELLOW!");
                        // Move to yellow stage and start timer
                        CurrentState = OVEN_YELLOW;
                        ES_Timer_InitTimer(OVEN_TIMER, YELLOW_TIME);

                        DB_printf("Oven started: Yellow\r\n");
                    }
                    break;

                default:
                    break;
            }

            break;

        case OVEN_YELLOW:
            switch (ThisEvent.EventType) {

                // User stops oven while yellow
                case ES_BUTTON:

                    if (ThisEvent.EventParam == OVEN_BUTTON) {

                        ES_Timer_StopTimer(OVEN_TIMER);
                        StopOven();
                        CurrentState = OVEN_INACTIVE;

                        DB_printf("Oven stopped: Yellow\r\n");

                        // Send yellow result and score to main game
                    }
                    break;

                // Yellow stage finished, move to green
                case ES_TIMEOUT:

                    if (ThisEvent.EventParam == OVEN_TIMER) {

                        KitchenDisplay_ShowMessage("GREEN!");
                        CurrentState = OVEN_GREEN;
                        ES_Timer_InitTimer(OVEN_TIMER, GREEN_TIME);

                        DB_printf("Oven: Green\r\n");
                    }
                    break;

                default:
                    break;
            }

            break;

        case OVEN_GREEN:
            switch (ThisEvent.EventType) {

                // User stops oven while green
                case ES_BUTTON:

                    if (ThisEvent.EventParam == OVEN_BUTTON) {

                        ES_Timer_StopTimer(OVEN_TIMER);
                        StopOven();
                        CurrentState = OVEN_INACTIVE;

                        DB_printf("Oven stopped: Green\r\n");

                    }
                    break;

                // Green stage finished, move to red
                case ES_TIMEOUT:

                    if (ThisEvent.EventParam == OVEN_TIMER) {

                        KitchenDisplay_ShowMessage("RED!");
                        CurrentState = OVEN_RED;
                        ES_Timer_InitTimer(OVEN_TIMER, RED_TIME);

                        DB_printf("Oven: Red\r\n");
                    }
                    break;

                default:
                    break;
            }

            break;

        case OVEN_RED:
            switch (ThisEvent.EventType) {

                // User stops oven while red
                case ES_BUTTON:

                    if (ThisEvent.EventParam == OVEN_BUTTON) {

                        ES_Timer_StopTimer(OVEN_TIMER);
                        StopOven();
                        CurrentState = OVEN_INACTIVE;

                        DB_printf("Oven stopped: Red\r\n");

                    }
                    break;

                // Red stage finished, automatically end baking
                case ES_TIMEOUT:

                    if (ThisEvent.EventParam == OVEN_TIMER) {

                        StopOven();

                        CurrentState = OVEN_INACTIVE;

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

static void StopOven(void) {

    // Stop oven timer
    ES_Timer_StopTimer(OVEN_TIMER);

    uint8_t score;

    switch (CurrentState) {
        case OVEN_YELLOW:
            score = 1;
            break;

        case OVEN_GREEN:
            score = 2;
            break;

        case OVEN_RED:
            score = 3;
            break;

        default:
            break;
    }

    DB_printf("Stopped at %d", CurrentState);

    // Send current oven state to main game
    ES_Event_t OvenEvent;
    OvenEvent.EventType = ES_SCORE;
    OvenEvent.EventParam = score;
    PostGameService(OvenEvent);

    // Post to main done with oven
    ES_Event_t GameEvent;
    GameEvent.EventType = ES_MOVE_STATE;
    GameEvent.EventParam = GAME_RESULTS;
    PostGameService(GameEvent);

    // Return oven to inactive state
    CurrentState = OVEN_INACTIVE;
}

/*------------------------------ End of file ------------------------------*/
