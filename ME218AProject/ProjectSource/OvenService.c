/****************************************************************************
 Module
   OvenService.c
****************************************************************************/
#include <xc.h>
#include <stdint.h>
#include <stdbool.h>

#include "ES_Configure.h"
#include "ES_Framework.h"
#include "ES_Timers.h"
#include "dbprintf.h"

#include "OvenService.h"
#include "Button_HAL.h"
#include "Result.h"
#include "GameService.h"

#define OVEN_TIMER 12
#define BAKE_TIME 3000u // 3 seconds for testing


typedef enum {
  Idle, Yellow, Green, Red
} OvenState_t;

static uint8_t      MyPriority;
static OvenState_t CurrentState = Idle;





bool InitOvenService(uint8_t Priority)
{
    ES_Event_t ThisEvent;
    MyPriority = Priority;

    ThisEvent.EventType = ES_INIT;
    if (ES_PostToService(MyPriority, ThisEvent) == true){
        return true;
    }
    else{
        return false;
    }
}



bool PostOvenService(ES_Event_t ThisEvent)
{
  return ES_PostToService(MyPriority, ThisEvent);
}




ES_Event_t RunOvenService(ES_Event_t ThisEvent)
{
  ES_Event_t ReturnEvent;
  ReturnEvent.EventType = ES_NO_EVENT;

  ES_Event_t ResultEvent;
  ResultEvent.EventType = ES_OVEN_RESULT;


  switch (ThisEvent.EventType)
  {
    case ES_INIT:
    {
      // No hardware initialization needed for oven service
    }
    break;

    case ES_BUTTON:
    {
      if (ThisEvent.EventParam == BTN_OVEN){
        switch (CurrentState)
        {
          case Idle:
            CurrentState = Yellow;
            ES_Timer_InitTimer(OVEN_TIMER, BAKE_TIME);
            DB_printf("Starting oven now:\r\n");
            DB_printf("Yellow state\r\n");
            break;
          case Yellow:
            ES_Timer_StopTimer(OVEN_TIMER);
            CurrentState = Idle;
            ResultEvent.EventParam = RESULT_YELLOW;
            DB_printf("Oven: stopped, posting result\r\n");
            PostGameService(ResultEvent);
            break;
          case Green:
            ES_Timer_StopTimer(OVEN_TIMER);
            CurrentState = Idle;
            ResultEvent.EventParam = RESULT_GREEN;
            PostGameService(ResultEvent);
            break;
          case Red:
            ES_Timer_StopTimer(OVEN_TIMER);
            CurrentState = Idle;
            ResultEvent.EventParam = RESULT_RED;
            PostGameService(ResultEvent);
            break;
          default:
            break;
        }
      }
    }
    break;

    case ES_TIMEOUT:
    {
      if (ThisEvent.EventParam == OVEN_TIMER)
      {
        switch (CurrentState)
        {
          case Yellow:
            CurrentState = Green;
            ES_Timer_InitTimer(OVEN_TIMER, BAKE_TIME);
            DB_printf("Green state\r\n");
            break;
          case Green:
            CurrentState = Red;
            ES_Timer_InitTimer(OVEN_TIMER, BAKE_TIME);
            DB_printf("Red state\r\n");
            break;
          case Red:
            CurrentState = Idle;
            ResultEvent.EventParam = RESULT_RED;
            PostGameService(ResultEvent);
            break;
          default:
            break;
        }
      }
    }
    break;

    case ES_GAME_RESET:
    {
      ES_Timer_StopTimer(OVEN_TIMER);
      CurrentState = Idle;
    }
    break;

    default:
    {
    }
    break;

  }

  return ReturnEvent;
}