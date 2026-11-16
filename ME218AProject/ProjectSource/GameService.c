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


/*---------------------------- Module Variables ---------------------------*/
//module level Priority variable
static uint8_t MyPriority;
static GameState_t CurrentState;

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

  clrScrn();
  DB_printf( "Game Initialization!\r\n");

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

 Description
   add your description here
****************************************************************************/
ES_Event_t RunGameService(ES_Event_t ThisEvent) {
  ES_Event_t ReturnEvent;
  ReturnEvent.EventType = ES_NO_EVENT; // assume no errors

  switch (CurrentState) {
    case GAME_INIT:
        switch (ThisEvent.EventType) {

            case ES_INIT:
                WelcomeScreen();
                break;

            case ES_BUTTON:
                if (ThisEvent.EventParam == BUTTON_ACTION) {
                    KitchenDisplay_Init();
                    DB_printf("\rTesting 1\r\n");
                    CurrentState++;
                    break;
                }

            default:
                break;
        }

        break;

    case GAME_START:
        switch (ThisEvent.EventType) {

            case ES_NEW_KEY:
                DB_printf("\rTesting 2\r\n");
                CurrentState++;
                break;

            default:
                break;
        }

        break;

    case GAME_FRIDGE:
        switch (ThisEvent.EventType) {

            case ES_NEW_KEY:
                DB_printf("\rTesting 3\r\n");
                CurrentState++;
                break;

            default:
                break;
        }

        break;

    case GAME_MIXER:
        switch (ThisEvent.EventType) {

            case ES_NEW_KEY:
                DB_printf("\rTesting 4\r\n");
                CurrentState++;
                break;

            default:
                break;
        }

        break;

    case GAME_OVEN:
        switch (ThisEvent.EventType) {

            case ES_NEW_KEY:
                DB_printf("\rTesting 5\r\n");
                CurrentState++;
                break;

            default:
                break;
        }

        break;

    case GAME_RESULTS:
        switch (ThisEvent.EventType) {

            case ES_NEW_KEY:
                DB_printf("\rTesting 6\r\n");
                CurrentState++;
                break;

            default:
                break;
        }

        break;

    case GAME_RESET:
        switch (ThisEvent.EventType) {

            case ES_NEW_KEY:
                DB_printf("\rTesting 7\r\n");
                CurrentState = GAME_INIT;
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

