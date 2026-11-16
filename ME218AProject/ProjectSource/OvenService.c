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


#define OVEN_TIMER 12
#define BAKE_TIME 5000u // 10 seconds for testing


typedef enum {
  Idle, Yellow, Green, Red, Result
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
            CurrentState = Result;
            DB_printf("Not cooked! Press button again to restart.\r\n");
            break;
          case Green:
            CurrentState = Result;
            DB_printf("Perfectly cooked! Press button again to restart.\r\n");
            break;
          case Red:
            CurrentState = Result;
            DB_printf("Overcooked! Press button again to restart.\r\n");
            break;
          case Result:
            CurrentState = Idle;
            DB_printf("Restarting. Press button to start.\r\n");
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
            CurrentState = Result;
            DB_printf("Food burned; restart\r\n");
            break;
          default:
            break;
        }
      }
    }
    break;

    default:
    {
    }
    break;

  }

  return ReturnEvent;
}