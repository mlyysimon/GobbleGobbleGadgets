/****************************************************************************
 Module
   MessageService.c

 Description
   Service created to print a message to the display, sending one
   character every second.

****************************************************************************/
/*----------------------------- Include Files -----------------------------*/
// This module
#include "MessageService.h"

// debugging printf()

// Hardware
#include <xc.h>
//#include <proc/p32mx170f256b.h>

// Event & Services Framework
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "dbprintf.h"
#include "LEDService.h"

/*----------------------------- Module Defines ----------------------------*/
#define ONE_SEC 1000

/*---------------------------- Module Variables ---------------------------*/
static uint8_t MyPriority;
static uint8_t messageIndex;
static const char message[] = "According to all known laws of aviation, \
there is no way a bee should be able to fly.";

/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
    InitMessageService

 Parameters
     uint8_t : the priority of this service

 Returns
     bool, false if error in initialization, true otherwise

 Description
     Saves away the priority, sets message index to 0 and returns 
     true on success
 
****************************************************************************/
bool InitMessageService(uint8_t Priority) {
    ES_Event_t ThisEvent;
    MyPriority = Priority;
    messageIndex = 0;

    DB_printf( "\rStarting Message Service\r\n");
    DB_printf( "compiled at %s on %s\r\n", __TIME__, __DATE__);

    // post the initial transition event
    ThisEvent.EventType = ES_INIT;
    return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
     PostMessageService

 Parameters
     ES_Event ThisEvent, the event to post to the queue

 Returns
     bool false if the enqueue operation failed, true otherwise

 Description
     Posts an event to this state machine's queue

****************************************************************************/
bool PostMessageService(ES_Event_t ThisEvent) {
    return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
    RunMessageService

 Parameters
   ES_Event ThisEvent, the event to process

 Returns
   ES_Event, ES_NO_EVENT if no error ES_ERROR otherwise

 Description
   Sends a character from the message to the LED service every second, 
   and wraps around to the beginning of the message when it reaches 
   the end.

****************************************************************************/
ES_Event_t RunMessageService(ES_Event_t ThisEvent) {
    ES_Event_t ReturnEvent;
    ReturnEvent.EventType = ES_NO_EVENT; // assume no errors

    switch (ThisEvent.EventType) {
        
        // start a timer for one second
        case ES_INIT: {
            DB_printf("ES_INIT received in MessageService\r\n");
            ES_Timer_InitTimer(MESSAGE_TIMER, ONE_SEC);
        }
        break;

        case ES_TIMEOUT: {
            if (ThisEvent.EventParam == MESSAGE_TIMER) {
                // send the next character in the message to the LED service
                ES_Event_t sendCharEvent;
                sendCharEvent.EventType = ES_NEW_CHAR;
                sendCharEvent.EventParam = message[messageIndex];
                PostLEDService(sendCharEvent);

                // increment the message index and wrap around if necessary
                if (++messageIndex >= sizeof(message) - 1) {
                    messageIndex = 0;
                }

                // restart the timer for one second
                ES_Timer_InitTimer(MESSAGE_TIMER, ONE_SEC);
            }
        }
        break;

        default: {}
        break;
    }

    return ReturnEvent;
}

/*------------------------------ End of file ------------------------------*/