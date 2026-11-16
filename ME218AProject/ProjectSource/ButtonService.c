/****************************************************************************
 Module
   ButtonService.c

****************************************************************************/

#include "../ProjectHeaders/ButtonService.h"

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

/*
event: ES_BUTTON
variable: MyPriority
*/


/*---------------------------- Module Variables ---------------------------*/
static uint8_t MyPriority;


/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
     InitButtonService

 Parameters
     uint8_t : the priorty of this service

 Returns
     bool, false if error in initialization, true otherwise

 Description
     Saves away the priority, and does any
     other required initialization for this service

****************************************************************************/
bool InitButtonService(uint8_t Priority)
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

/****************************************************************************
 Function
     PostButtonService

 Parameters
     ES_Event ThisEvent ,the event to post to the queue

 Returns
     bool false if the Enqueue operation failed, true otherwise

 Description
     Posts an event to this state machine's queue

****************************************************************************/
bool PostButtonService(ES_Event_t ThisEvent)
{
  return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
    RunButtonService

 Parameters
   ES_Event : the event to process

 Returns
   ES_Event, ES_NO_EVENT if no error ES_ERROR otherwise

 Description
   add your description here

****************************************************************************/
ES_Event_t RunButtonService(ES_Event_t ThisEvent)
{
  ES_Event_t ReturnEvent;
  ReturnEvent.EventType = ES_NO_EVENT; // assume no errors

  switch (ThisEvent.EventType)
  {
    case ES_INIT:
    {
      // No hardware initialization needed for button service
    }
    break;

    case ES_BUTTON:
    {
      // Handle button press event
      switch (ThisEvent.EventParam)
      {
        case BTN_START:
          {
            DB_printf("Button pressed: %d\r\n", ThisEvent.EventParam);
          }
          break;
        case BTN_RESET:
          {
            DB_printf("Button pressed: %d\r\n", ThisEvent.EventParam);
          }
        break;
        case BTN_MIXER:
          {
            PostMixerService(ThisEvent); // Post the event to MixerService
          }
          break;
        case BTN_OVEN:
          {
            PostOvenService(ThisEvent); // Post the event to OvenService
          }
          break;
        default:
          // Handle unknown button press
          break;
      }
    }
    break;

    default:
    {
      // Handle any other events if necessary
    }
    break;
  }

  return ReturnEvent;
  
}
