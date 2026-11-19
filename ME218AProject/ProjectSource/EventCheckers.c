/****************************************************************************
 Module
   EventCheckers.c

 Revision
   1.0.1

 Description
   This is the sample for writing event checkers along with the event
   checkers used in the basic framework test harness.

 Notes
   Note the use of static variables in sample event checker to detect
   ONLY transitions.

 History
 When           Who     What/Why
 -------------- ---     --------
 08/06/13 13:36 jec     initial version
****************************************************************************/

#include <stdlib.h>
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "ES_Events.h"
#include "ES_ServiceHeaders.h"
#include "EventCheckers.h"

#include "Button_HAL.h"
#include "Joystick_HAL.h"
#include "IR_HAL.h"

#include "dbprintf.h"

// Module Defines
#define NUM_BUTTONS 4
#define JOY_ADC_CENTER 512
#define JOYSTICK_THRESHOLD 200
#define JOYSTICK_RELEASE_THRESHOLD 100
#define DOOR_DEBOUNCE_MS 30

/****************************************************************************
 Function
   Check4Keystroke
 Parameters
   None
 Returns
   bool: true if a new key was detected & posted
 Description
   checks to see if a new key from the keyboard is detected and, if so,
   retrieves the key and posts an ES_NewKey event to TestHarnessService0
 Notes
   The functions that actually check the serial hardware for characters
   and retrieve them are assumed to be in ES_Port.c
   Since we always retrieve the keystroke when we detect it, thus clearing the
   hardware flag that indicates that a new key is ready this event checker
   will only generate events on the arrival of new characters, even though we
   do not internally keep track of the last keystroke that we retrieved.
 Author
   J. Edward Carryer, 08/06/13, 13:48
****************************************************************************/
bool Check4Keystroke(void)
{
  if (IsNewKeyReady())   // new key waiting?
  {
    ES_Event_t ThisEvent;
    ThisEvent.EventType   = ES_NEW_KEY;
    ThisEvent.EventParam  = GetNewKey();
    ES_PostAll(ThisEvent);
    return true;
  }
  return false;
}

bool CheckButton(void) {
    static bool lastButtonState[NUM_BUTTONS] = {}; //initializes to false
    bool currentButtonState[NUM_BUTTONS] = {};
    bool EventDetected = false;

    // loop through all buttons
    for (uint8_t button = 0; button < NUM_BUTTONS; button++) {
      currentButtonState[button] = Button_IsPressed(button); // check if pressed

      // if going from up to down, post and event
      if (currentButtonState[button] && !lastButtonState[button]) {
        ES_Event_t ThisEvent;
        ThisEvent.EventType = ES_BUTTON;
        ThisEvent.EventParam = button;
        if (ES_PostAll(ThisEvent)) {
          EventDetected = true;
        }
      }

      // remember state
      lastButtonState[button] = currentButtonState[button];
    }

    return EventDetected;
}

bool CheckJoystick(void) {

  // ready to detect a new movement? (at center)
  static bool joystickReady = true;

  // read x and y values of joystick
  int16_t x = Joystick_ReadX();
  int16_t y = Joystick_ReadY();

  // calculate distance from center
  int16_t dx = x - JOY_ADC_CENTER;
  int16_t dy = y - JOY_ADC_CENTER;

  // tracker for joystick direction, starts at center
  JoystickDirection_t currentDirection = JOY_CENTER;

  // tracker for new event created
  bool EventDetected = false;

  // prioritize dominant movement
  if (abs(dx) > abs(dy)) {
    if (dx > JOYSTICK_THRESHOLD) {
      currentDirection = JOY_RIGHT;
    } else if (dx < -JOYSTICK_THRESHOLD) {
      currentDirection = JOY_LEFT;
    }
  } else {
    if (dy > JOYSTICK_THRESHOLD) {
      currentDirection = JOY_DOWN;
    } else if (dy < -JOYSTICK_THRESHOLD) {
      currentDirection = JOY_UP;
    }
  }

  // set the joystick back to ready if it's close to the center
  if (abs(dx) < JOYSTICK_RELEASE_THRESHOLD && abs(dy) < JOYSTICK_RELEASE_THRESHOLD) {
    joystickReady = true;
  
  // if the joystick was ready and it moved somewhere, post the event
  } else if (joystickReady && currentDirection != JOY_CENTER) {
      ES_Event_t ThisEvent;
    ThisEvent.EventType = ES_JOYSTICK;
    ThisEvent.EventParam = currentDirection;
    EventDetected = ES_PostAll(ThisEvent);

    // keep joystick unready until it returns to center (caveat: movement must actually get posted)
    if (EventDetected) {
      joystickReady = false;
    }
  }

  return EventDetected;
}

bool CheckDoor(void) {
  static bool initialized = false;
  static bool lastDoorOpen = false;

  bool currentDoorOpen = DoorIsOpen();
  bool EventDetected = false;

  // in the first check, set lastDoorOpen to current state, never look at this again
  if (!initialized) {
    lastDoorOpen = currentDoorOpen;
    initialized = true;
    return false;
  }

  // If door state has changed, post an event
    if (currentDoorOpen != lastDoorOpen) {

        DB_printf("\rDoor Status %d\r\n", currentDoorOpen);

        ES_Event_t ThisEvent;

        // set type based on whether door is open or not
        ThisEvent.EventType = currentDoorOpen? ES_DOOR_OPEN : ES_DOOR_CLOSED; 
        ThisEvent.EventParam = 0;

        // Send door event to fridge service
        EventDetected = PostFridgeService(ThisEvent);

        if (EventDetected) {
          lastDoorOpen = currentDoorOpen;
        }

    }

  return EventDetected;
}


