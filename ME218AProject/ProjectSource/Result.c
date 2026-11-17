/****************************************************************************
 Module
   ResultService.c

****************************************************************************/

#include "../ProjectHeaders/Result.h"

#include <xc.h>

// Event & Services Framework
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "ES_Port.h"
#include "terminal.h"
#include "dbprintf.h"
#include "Button_HAL.h"
#include "OvenService.h"
#include "Result.h"
#include "GameService.h"
#include "TreatService.h"



/*---------------------------- Module Variables ---------------------------*/
static uint8_t MyPriority;


/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
     InitResultService

 Parameters
     uint8_t : the priorty of this service

 Returns
     bool, false if error in initialization, true otherwise

 Description
     Saves away the priority, and does any
     other required initialization for this service

****************************************************************************/
bool InitResultService(uint8_t Priority)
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
     PostResultService

 Parameters
     ES_Event ThisEvent ,the event to post to the queue

 Returns
     bool false if the Enqueue operation failed, true otherwise

 Description
     Posts an event to this state machine's queue

****************************************************************************/
bool PostResultService(ES_Event_t ThisEvent)
{
  return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
    RunResultService

 Parameters
   ES_Event : the event to process

 Returns
   ES_Event, ES_NO_EVENT if no error ES_ERROR otherwise

 Description
   add your description here

****************************************************************************/
ES_Event_t RunResultService(ES_Event_t ThisEvent)
{
    ES_Event_t ReturnEvent;
    ReturnEvent.EventType = ES_NO_EVENT; // assume no errors

    switch (ThisEvent.EventType)
    {
        case ES_INIT:
        {
            // No hardware initialization needed for result service
        }
        break;

        case ES_OVEN_RESULT:
        {
            switch (ThisEvent.EventParam)
            {
                case RESULT_YELLOW:
                    DB_printf("Oven result: Undercooked\r\n");
                    break;
                case RESULT_GREEN:
                    DB_printf("Oven result: Perfectly cooked\r\n");
                    PostTreatService(ThisEvent);
                    break;
                case RESULT_RED:
                    DB_printf("Oven result: Burned\r\n");
                    break;
            }            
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
