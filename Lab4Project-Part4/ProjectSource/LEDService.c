/****************************************************************************
 Module
   LEDService.c

 Description
   Service created to update LED display with new characters

****************************************************************************/
/*----------------------------- Include Files -----------------------------*/
// This module
#include "LEDService.h"

// debugging printf()

// Hardware
#include <xc.h>
//#include <proc/p32mx170f256b.h>

// Event & Services Framework
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "dbprintf.h"
#include "DM_Display.h"
#include "ES_DeferRecall.h"

/*---------------------------- Module Types ---------------------------*/
typedef enum { 
    IDLE, 
    UPDATING
} CurrentState_t;

/*---------------------------- Module Variables ---------------------------*/
static uint8_t MyPriority;
static CurrentState_t currentState;
static ES_Event_t DeferralQueue[3 + 1];

/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
     InitLEDService

 Parameters
     uint8_t : the priority of this service

 Returns
     bool, false if error in initialization, true otherwise

 Description
     Saves away the priority, initializes the deferral queue, and
     sets the current state to IDLE. Returns true on success
 
****************************************************************************/
bool InitLEDService(uint8_t Priority) {
    ES_Event_t ThisEvent;
    MyPriority = Priority;
    currentState = IDLE;
    ES_InitDeferralQueueWith(DeferralQueue, 3);

    DB_printf( "\rStarting LED Service\r\n");
    DB_printf( "compiled at %s on %s\r\n", __TIME__, __DATE__);

    // post the initial transition event
    ThisEvent.EventType = ES_INIT;
    return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
     PostLEDService

 Parameters
     ES_Event ThisEvent, the event to post to the queue

 Returns
     bool false if the enqueue operation failed, true otherwise

 Description
     Posts an event to this state machine's queue

****************************************************************************/
bool PostLEDService(ES_Event_t ThisEvent) {
    return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
    RunLEDService

 Parameters
   ES_Event ThisEvent, the event to process

 Returns
   ES_Event, ES_NO_EVENT if no error ES_ERROR otherwise

 Description
   In IDLE state: when a new character is received, the service scrolls 
   the display buffer, adds the new character to the right side of the 
   display buffer, posts an event to update the display, and transitions
   to the UPDATING state.
   
   In UPDATING state: service waits for the display update to complete 
   before returning to the IDLE state. If a new character is received 
   while in the UPDATING state, it is deferred until the display update
   is complete.

****************************************************************************/
ES_Event_t RunLEDService(ES_Event_t ThisEvent) {
    ES_Event_t ReturnEvent;
    ReturnEvent.EventType = ES_NO_EVENT; // assume no errors

    switch (currentState) {
        case IDLE: {
            if (ThisEvent.EventType == ES_INIT) {
                DB_printf("\rES_INIT received in Service %d\r\n", MyPriority);
            }

            if (ThisEvent.EventType == ES_NEW_CHAR) {
                DB_printf("ES_NEW_CHAR received with -> %c <- in Service %d\r\n", (char)ThisEvent.EventParam, MyPriority);
        
                // Scroll buffer to the left by 4 columns to make room for new character
                DM_ScrollDisplayBuffer(4);

                // Add new character to the right side of the display buffer
                DM_AddChar2DisplayBuffer((char)ThisEvent.EventParam);

                // Update current state
                currentState = UPDATING;
                DB_printf("Updating display...\r\n");

                // Post an event to update the display
                ES_Event_t UpdateEvent;
                UpdateEvent.EventType = ES_DISPLAY_UPDATE;
                PostLEDService(UpdateEvent);
            }
        }
        break;

        case UPDATING: {
            if (ThisEvent.EventType == ES_DISPLAY_UPDATE) {
                
                // update and check if all rows have been completed
                if (DM_TakeDisplayUpdateStep()) {
                    DB_printf("Display updated successfully.\r\n");
                    
                    // Transition back to IDLE state
                    currentState = IDLE;

                    // Recall any deferred events
                    if (ES_RecallEvents(MyPriority, DeferralQueue)) {
                        DB_printf("Recalled deferred events in Service %d\r\n", MyPriority);
                    }

                // if not, post another event to update the display
                } else {
                    PostLEDService(ThisEvent);
                }
            }

            // Defer any new character events while updating
            if (ThisEvent.EventType == ES_NEW_CHAR) {
                ES_DeferEvent(DeferralQueue, ThisEvent);
            }
        }
        break;

        default: {}
        break;
    }

    return ReturnEvent;
}

/*------------------------------ End of file ------------------------------*/