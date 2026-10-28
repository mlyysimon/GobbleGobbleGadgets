/****************************************************************************
 Module
   KeyService.c

 Description
   Service created for Part 3.5 of Lab 3.

****************************************************************************/
/*----------------------------- Include Files -----------------------------*/
// This module
#include "KeyService.h"

// debugging printf()

// Hardware
#include <xc.h>
//#include <proc/p32mx170f256b.h>

// Event & Services Framework
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "ES_Port.h"
#include "terminal.h"
#include "dbprintf.h"

/*---------------------------- Module Variables ---------------------------*/
static uint8_t MyPriority;

/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
     InitKeyService

 Parameters
     uint8_t : the priority of this service

 Returns
     bool, false if error in initialization, true otherwise

 Description
     Saves away the priority and returns true on success
 
****************************************************************************/
bool InitKeyService(uint8_t Priority) {
    ES_Event_t ThisEvent;
    MyPriority = Priority;

    DB_printf( "\rStarting Key Service\r\n");
    DB_printf( "compiled at %s on %s\r\n", __TIME__, __DATE__);
    DB_printf( "\r\nPress 'm' or 'e' to test key events\r\n");

    // post the initial transition event
    ThisEvent.EventType = ES_INIT;
    return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
     PostKeyService

 Parameters
     ES_Event ThisEvent, the event to post to the queue

 Returns
     bool false if the enqueue operation failed, true otherwise

 Description
     Posts an event to this state machine's queue

****************************************************************************/
bool PostKeyService(ES_Event_t ThisEvent) {
    return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
    RunKeyService

 Parameters
   ES_Event ThisEvent, the event to process

 Returns
   ES_Event, ES_NO_EVENT if no error ES_ERROR otherwise

 Description
   Processes incoming key events and posts custom events for
   the 'm' and 'e' keys. Prints the event information when
   the custom events are received.

****************************************************************************/
ES_Event_t RunKeyService(ES_Event_t ThisEvent) {
    ES_Event_t ReturnEvent;
    ReturnEvent.EventType = ES_NO_EVENT; // assume no errors

    switch (ThisEvent.EventType) {
    case ES_INIT: {
        DB_printf("\rES_INIT received in Service %d\r\n", MyPriority);
    }
    break;

    case ES_NEW_KEY: {
        DB_printf("ES_NEW_KEY received with -> %c <- in Service %d\r\n", (char)ThisEvent.EventParam, MyPriority);
        
        // if the key pressed is 'm' create a newEvent and post it to the KeyService
        if ('m' == ThisEvent.EventParam) {
            ES_Event_t NewEvent = {ES_KEY_M_PRESSED, 'm'};
            PostKeyService(NewEvent);

        // if the key pressed is 'e' create a newEvent and post it to the KeyService
        } else if ('e' == ThisEvent.EventParam) {
            ES_Event_t NewEvent = {ES_KEY_E_PRESSED, 'e'};
            PostKeyService(NewEvent);
        }
    }
    break;

    // print out the service, event, and key pressed
    case ES_KEY_M_PRESSED: {
        DB_printf("KeyService: %d\r\n", MyPriority);
        DB_printf("Event: ES_KEY_M_PRESSED\r\n");
        DB_printf("Key: %c\r\n", ThisEvent.EventParam);
    }
    break;

    // print out the service, event, and key pressed
    case ES_KEY_E_PRESSED: {
        DB_printf("KeyService: %d\r\n", MyPriority);
        DB_printf("Event: ES_KEY_E_PRESSED\r\n");
        DB_printf("Key: %c\r\n", ThisEvent.EventParam);
    }
    break;

    default: {}
        break;
    }

    return ReturnEvent;
}

/*------------------------------ End of file ------------------------------*/
