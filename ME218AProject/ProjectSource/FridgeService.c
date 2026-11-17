/****************************************************************************
 Module
   FridgeService.c

 Description
   This is the Fridge sub-service for the ME218A Project

 Notes

 History
 When           Who     What/Why
 -------------- ---     --------
 11/16/26.      MS      Start coding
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

/*---------------------------- Module Variables ---------------------------*/
//module level Priority variable
static uint8_t MyPriority;
static FridgeState_t CurrentState;

/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
     InitFridgeService

 Parameters
     uint8_t : the priorty of this service

 Returns
     bool, false if error in initialization, true otherwise

 Description
     Saves away the priority, and does any
     other required initialization for this service
****************************************************************************/
bool InitFridgeService(uint8_t Priority) {
  MyPriority = Priority;
  CurrentState = FRIDGE_INACTIVE;

  DB_printf( "Fridge Initialized!\r\n");

  return true;
}

/****************************************************************************
 Function
     PostFridgeService

 Parameters
     ES_Event ThisEvent ,the event to post to the queue

 Returns
     bool false if the Enqueue operation failed, true otherwise

 Description
     Posts an event to this state machine's queue
****************************************************************************/
bool PostFridgeService(ES_Event_t ThisEvent) {
  return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
    RunFridgeService

 Parameters
   ES_Event : the event to process

 Returns
   ES_Event, ES_NO_EVENT if no error ES_ERROR otherwise

 Description
   add your description here
****************************************************************************/
ES_Event_t RunFridgeService(ES_Event_t ThisEvent) {
    ES_Event_t ReturnEvent;
    ReturnEvent.EventType = ES_NO_EVENT; // assume no errors

    // if received instruction to reset, move back to fridge inactive state and reset display
    if (ThisEvent.EventType == ES_MOVE_STATE && ThisEvent.EventParam == FRIDGE_INACTIVE) {
        CurrentState = FRIDGE_INACTIVE;
        LCD_FillScreen(LCD_FRIDGE, 0x0000);
    }

    switch (CurrentState) {
        case FRIDGE_INACTIVE:
            switch (ThisEvent.EventType) {

                case ES_MOVE_STATE:
                    if (ThisEvent.EventParam == FRIDGE_WAIT_OPEN) {
                        CurrentState = FRIDGE_WAIT_OPEN;
                        LCD_FillScreen(LCD_FRIDGE, 0xF800);
                        DB_printf("\rFridge entered WAIT_OPEN state\r\n");
                    }
                    break;

                default:
                    break;
            }

            break;

        case FRIDGE_WAIT_OPEN:
            switch (ThisEvent.EventType) {

                default:
                    break;
            }

            break;

        case FRIDGE_SELECT_INGREDIENT:
            switch (ThisEvent.EventType) {

                default:
                    break;
            }

            break;

        case FRIDGE_SELECT_QUANTITY:
            switch (ThisEvent.EventType) {

                default:
                    break;
            }

            break;

        case FRIDGE_CHOICE:
            switch (ThisEvent.EventType) {

                default:
                    break;
            }

            break;

        case FRIDGE_WAIT_CLOSE:
            switch (ThisEvent.EventType) {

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

