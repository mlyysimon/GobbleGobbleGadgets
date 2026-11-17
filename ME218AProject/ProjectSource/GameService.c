/****************************************************************************
 Module
   GameService.c

****************************************************************************/

#include "../ProjectHeaders/GameService.h"

#include <xc.h>

// Event & Services Framework
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "ES_Port.h"
#include "terminal.h"
#include "dbprintf.h"
#include "Button_HAL.h"
#include "MixerService.h"
#include "OvenService.h"
#include "Result.h"
#include "GameService.h"

#define INACTIVE_TIMER 11
#define INACTIVITY_TIME 20000

#define RESET_TIMER 10
#define RESET_TIME 1000



/*---------------------------- Module Variables ---------------------------*/
static uint8_t MyPriority;
static GameState_t CurrentState = GAME_INIT;



static void EnterReset(void)
{
  ES_Event_t ResetEvent = { ES_GAME_RESET, 0 };

  ES_Timer_StopTimer(INACTIVE_TIMER);
  ES_Timer_InitTimer(RESET_TIMER, RESET_TIME);    // starts the 2 s reset countdown
  PostMixerService(ResetEvent);                   // tell the mixer to stop
  PostOvenService(ResetEvent);                    // tell the oven to stop
  CurrentState = GAME_RESET;
  DB_printf("Game: resetting\r\n");
}

/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
     InitGameService

****************************************************************************/
bool InitGameService(uint8_t Priority)
{
    ES_Event_t ThisEvent;
    MyPriority = Priority;
    CurrentState = GAME_INIT;

    ThisEvent.EventType = ES_INIT;
    if (ES_PostToService(MyPriority, ThisEvent) == true){
        return true;
    }
    else{
        return false;
    }

}

/****************************************************************************
 Function
     PostGameService

****************************************************************************/
bool PostGameService(ES_Event_t ThisEvent)
{
  return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
    RunGameService

****************************************************************************/
ES_Event_t RunGameService(ES_Event_t ThisEvent)
{
    ES_Event_t ReturnEvent;
    ReturnEvent.EventType = ES_NO_EVENT; // assume no errors


    if ((ThisEvent.EventType == ES_BUTTON) && (ThisEvent.EventParam != BTN_RESET) && (CurrentState == GAME_IDLE | CurrentState == GAME_FRIDGE | CurrentState == GAME_MIXER | CurrentState == GAME_OVEN)){
        ES_Timer_InitTimer( INACTIVE_TIMER,  INACTIVITY_TIME);
    }


    if ((ThisEvent.EventType == ES_TIMEOUT) && (ThisEvent.EventParam == INACTIVE_TIMER) && (CurrentState == GAME_FRIDGE | CurrentState == GAME_MIXER | CurrentState == GAME_OVEN | CurrentState == GAME_RESULTS)){
        EnterReset();
    }

    if ((ThisEvent.EventType == ES_BUTTON) && (ThisEvent.EventParam == BTN_RESET) && (CurrentState == GAME_FRIDGE | CurrentState == GAME_MIXER | CurrentState == GAME_OVEN | CurrentState == GAME_RESULTS)){
        ES_Timer_StopTimer(INACTIVE_TIMER);
        EnterReset();
    }

    if (ThisEvent.EventType == ES_OVEN_RESULT && CurrentState != GAME_OVEN) {
      DB_printf("Game: oven result ignored, state %d\r\n", CurrentState);
    }
    

    switch (CurrentState){
        case GAME_INIT:
            DB_printf("in Init State");
            if ((ThisEvent.EventType == ES_BUTTON) && (ThisEvent.EventParam == BTN_START)){
                DB_printf("Game Initiated!");
                CurrentState = GAME_FRIDGE;
            } 
        break;

        case GAME_IDLE:
            DB_printf("in Idle State");
            if ((ThisEvent.EventType == ES_BUTTON) && (ThisEvent.EventParam == BTN_START)){
                DB_printf("Game Start!");
                CurrentState = GAME_FRIDGE;
            } 
            
        break;

        case GAME_FRIDGE:
            if ((ThisEvent.EventType == ES_BUTTON) && (ThisEvent.EventParam == BTN_START)){
                DB_printf("Fridge complete, move on to mixer!");
                CurrentState = GAME_MIXER;
            } 
        break;

        case GAME_MIXER:
            if ((ThisEvent.EventType == ES_BUTTON) && (ThisEvent.EventParam == BTN_MIXER)){
                PostMixerService(ThisEvent);
            }
            if ((ThisEvent.EventType == ES_TIMEOUT) && (ThisEvent.EventParam == MIXER_TIMER)){
                DB_printf("Mixer Stopped, move on to oven!");
                CurrentState = GAME_OVEN;
            }
        break;

        case GAME_OVEN:
            if ((ThisEvent.EventType == ES_BUTTON) && (ThisEvent.EventParam == BTN_OVEN)){
                PostOvenService(ThisEvent);
            }
            if (ThisEvent.EventType == ES_OVEN_RESULT){
                PostResultService(ThisEvent);
                CurrentState = GAME_RESULTS;
            }
        break;

        case GAME_RESULTS:

        break;

        case GAME_RESET:
    
            ES_Timer_InitTimer(RESET_TIMER, RESET_TIME);
            if ((ThisEvent.EventType == ES_TIMEOUT) && (ThisEvent.EventParam == RESET_TIMER)){
                CurrentState = GAME_IDLE;
            }

        break;


        Default:
        {
            // No other events are handled by this service
        }
        break;
    }


  return ReturnEvent;
  
}
