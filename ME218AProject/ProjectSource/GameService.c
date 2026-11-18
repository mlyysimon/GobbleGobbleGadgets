/****************************************************************************
 Module
   GameService.c

 Description
   This is the main game service for the ME218A Project

 Notes

 History
 When           Who     What/Why
 -------------- ---     --------
 11/14/26.      MS      Start coding
****************************************************************************/
/*----------------------------- Include Files -----------------------------*/
// This module
#include "../ProjectHeaders/GameService.h"
#include "../ProjectHeaders/FridgeService.h"

// Hardware
#include <xc.h>

// Event & Services Framework
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "ES_DeferRecall.h"
#include "terminal.h"
#include "dbprintf.h"
#include "../LCD_HAL.h"
#include "../KitchenDisplay.h"
#include "../Button_HAL.h"
#include "../FridgeDisplay.h"

/*----------------------------- Module Defines ----------------------------*/
#define INACTIVE_TIME 20000 // 20 seconds
#define MESSAGE_TIME 1000 // 3.5 seconds
#define NUM_INTRO_MESSAGES 4

/*---------------------------- Module Variables ---------------------------*/
//module level Priority variable
static uint8_t MyPriority;
static GameState_t CurrentState;
static uint8_t introIndex;
static uint8_t fridgeScore;

static const char *IntroMessages[NUM_INTRO_MESSAGES] = {
    "Ahh.. Gorbon Gabsey sent me a new chef? Good gravy... Well, let's see what you can do!",
    "Today, we'll be making...\n...\n...\n... PUMPKIN PIE!",
    "I'll show you hints for each step, but don't expect me to hold your wing.",
    "Now, let's get cooking! Chop chop!"
};

/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
     InitGameService

 Parameters
     uint8_t : the priorty of this service

 Returns
     bool, false if error in initialization, true otherwise

 Description
     Saves away the priority, and does any
     other required initialization for this service
****************************************************************************/
bool InitGameService(uint8_t Priority) {
  ES_Event_t ThisEvent;

  MyPriority = Priority;
  CurrentState = GAME_INIT;
  introIndex = 0;
  fridgeScore = 0;

  clrScrn();
  DB_printf( "\rGame Initialization!\r\n");

  // post the initial transition event
  ThisEvent.EventType = ES_INIT;
  return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
     PostGameService

 Parameters
     ES_Event ThisEvent ,the event to post to the queue

 Returns
     bool false if the Enqueue operation failed, true otherwise

 Description
     Posts an event to this state machine's queue
****************************************************************************/
bool PostGameService(ES_Event_t ThisEvent) {
  return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
    RunGameService

 Parameters
   ES_Event : the event to process

 Returns
   ES_Event, ES_NO_EVENT if no error ES_ERROR otherwise
****************************************************************************/
ES_Event_t RunGameService(ES_Event_t ThisEvent) {
    ES_Event_t ReturnEvent;
    ReturnEvent.EventType = ES_NO_EVENT; // assume no errors
    bool enteringReset = false;

    // every user input during the game will refresh the inactivity timer
    if ((ThisEvent.EventType == ES_BUTTON || ThisEvent.EventType == ES_JOYSTICK || ThisEvent.EventType == ES_USER_ACTIVITY) 
        && (CurrentState == GAME_FRIDGE || CurrentState == GAME_MIXER || CurrentState == GAME_OVEN)) {
        ES_Timer_InitTimer(INACTIVITY_TIMER, INACTIVE_TIME);
    }

    // if the inactivity timer times out at any game state, reset the game and display inactivity message to alert user
    if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == INACTIVITY_TIMER && (CurrentState == GAME_FRIDGE || CurrentState == GAME_MIXER || CurrentState == GAME_OVEN)) {
        CurrentState = GAME_RESET;
        enteringReset = true;
        KitchenDisplay_ShowInactiveMessage();
        ES_Timer_InitTimer(MESSAGE_TIMER, MESSAGE_TIME);
    }

    // if the user presses the reset button at any game state, reset the game and display the reset message and alert user
    if (ThisEvent.EventType == ES_NEW_KEY && ThisEvent.EventParam == 'r' && (CurrentState == GAME_START || CurrentState == GAME_FRIDGE || CurrentState == GAME_MIXER || CurrentState == GAME_OVEN)) {
        CurrentState = GAME_RESET;
        enteringReset = true;
        KitchenDisplay_ShowMessage("Well, that was a hot mess...Let's give it another shot!");
        ES_Timer_InitTimer(MESSAGE_TIMER, MESSAGE_TIME);
    }

    // after getting command to reset immediately post to sub-state machines to return to inactive state
    if (enteringReset) {
        ES_Timer_StopTimer(INACTIVITY_TIMER);

        ES_Event_t ResetEvent;
        ResetEvent.EventType = ES_MOVE_STATE;
        ResetEvent.EventParam = 0;
        ES_PostList00(ResetEvent);
    }

    switch (CurrentState) {
    case GAME_INIT:
        switch (ThisEvent.EventType) {

            case ES_INIT:
                // display welcome screen
                WelcomeScreen();
                break;

            case ES_BUTTON:
                // pressed start, begin game with intro sequence and start inactivity timer
                if (ThisEvent.EventParam == BUTTON_ACTION) {
                    CurrentState = GAME_START;
                    KitchenDisplay_Init();
                    KitchenDisplay_PhaseTracker(GAME_START);
                    ES_Timer_InitTimer(MESSAGE_TIMER, MESSAGE_TIME);
                    break;
                }

            default:
                break;
        }

        break;

    case GAME_START:
        switch (ThisEvent.EventType) {

            case ES_TIMEOUT:

                if (ThisEvent.EventParam == MESSAGE_TIMER) {
                    // display intro message
                    if (introIndex < NUM_INTRO_MESSAGES) {
                        KitchenDisplay_ShowMessage(IntroMessages[introIndex]);
                    // when intro message finishes, display the fridge hint
                    } else {
                        KitchenDisplay_ShowImage(BITMAP_FRIDGE_OPEN);
                        KitchenDisplay_PhaseTracker(GAME_FRIDGE);
                    }
                    introIndex++;

                    // Keep displaying messages until finished the sequence and move to fridge state
                    if (introIndex <= NUM_INTRO_MESSAGES) {
                        ES_Timer_InitTimer(MESSAGE_TIMER, MESSAGE_TIME);
                    } else {
                        introIndex = 0;
                        ES_Timer_InitTimer(INACTIVITY_TIMER, INACTIVE_TIME);
                        CurrentState = GAME_FRIDGE;

                        ES_Event_t FridgeEvent;
                        FridgeEvent.EventType = ES_MOVE_STATE;
                        FridgeEvent.EventParam = FRIDGE_WAIT_OPEN;
                        PostFridgeService(FridgeEvent);
                    }
                }
                break;

            default:
                break;
        }

        break;

    case GAME_FRIDGE:
        switch (ThisEvent.EventType) {

            case ES_SCORE:
                fridgeScore = ThisEvent.EventParam;
                DB_printf("\rFridge Score: %d\r\n", fridgeScore);
            break;

            case ES_MOVE_STATE:
                if (ThisEvent.EventParam == GAME_MIXER) {

                    // Move to Mixer State
                    CurrentState = GAME_MIXER;
                    KitchenDisplay_ShowImage(BITMAP_MIXER);
                    KitchenDisplay_PhaseTracker(GAME_MIXER);

                    // Restart inactivity timer
                    ES_Timer_InitTimer(INACTIVITY_TIMER, INACTIVE_TIME);
                }
                break;

            default:
                break;
        }

        break;

    case GAME_MIXER:
        switch (ThisEvent.EventType) {

            default:
                break;
        }

        break;

    case GAME_OVEN:
        switch (ThisEvent.EventType) {

            default:
                break;
        }

        break;

    case GAME_RESULTS:
        switch (ThisEvent.EventType) {

            default:
                break;
        }

        break;

    // resetting the game
    case GAME_RESET:

        // reset all parameters here
        introIndex = 0;
        fridgeScore = 0;

        switch (ThisEvent.EventType) {

            // when done sending reset/inactivity message return to init (welcome screen)
            case ES_TIMEOUT:
                if (ThisEvent.EventParam == MESSAGE_TIMER) {
                    CurrentState = GAME_INIT;
                    ES_Event_t ThisEvent;
                    ThisEvent.EventType = ES_INIT;
                    PostGameService(ThisEvent);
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

/*------------------------------ End of file ------------------------------*/

