/****************************************************************************
 Module
   EventCheckers.c

 Description
   Detects user inputs and generates Events and Services
   Framework events for the GobbleGobbleGadgets application.

   Monitors terminal keystrokes, button presses, joystick
   movement, and fridge door state changes.

   Uses edge detection to prevent repeated events while
   an input remains active.

 Notes
   Event checkers are polled by the Events and Services
   Framework and return true when an event is detected
   and successfully posted.

 History
   When           Who     What/Why
   -------------- ---     --------
   11/14/26       CG      Door checker
   11/15/26       MS      Adding button and joystick event checkers
   11/17/26       MS      Merged code
****************************************************************************/

/*----------------------------- Include Files -----------------------------*/

// Standard Libraries
#include <stdlib.h>

// Events and Services Framework
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "ES_Events.h"
#include "ES_ServiceHeaders.h"
#include "EventCheckers.h"

// Hardware Abstraction Layers
#include "Button_HAL.h"
#include "Joystick_HAL.h"
#include "IR_HAL.h"

// Debugging
#include "dbprintf.h"

/*---------------------------- Module Defines ----------------------------*/

// Number of physical buttons
#define NUM_BUTTONS 4

// Joystick ADC center and movement thresholds
#define JOY_ADC_CENTER 512
#define JOYSTICK_THRESHOLD 200
#define JOYSTICK_RELEASE_THRESHOLD 100

/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
   CheckButton

 Returns
   bool: True if a button press event was successfully posted,
         false otherwise

 Description
   Monitors the state of each physical pushbutton.

   Compares the current button states against their previously
   recorded states to detect new button presses.

   Generates an ES_BUTTON event containing the index of
   the pressed button and broadcasts it to the services.

   Updates the stored button states after each check.

 Notes
   Detects press transitions only, not button releases.
****************************************************************************/
bool CheckButton(void) {

    // Preserve previous button states between framework checks
    static bool lastButtonState[NUM_BUTTONS] = {};

    // Store current button readings
    bool currentButtonState[NUM_BUTTONS] = {};
    bool EventDetected = false;

    // Check each physical button
    for (uint8_t button = 0; button < NUM_BUTTONS; button++) {
      currentButtonState[button] = Button_IsPressed(button);

      // Detect a new press when the button transitions from released to pressed
      if (currentButtonState[button] && !lastButtonState[button]) {
        ES_Event_t ThisEvent;
        ThisEvent.EventType = ES_BUTTON;
        ThisEvent.EventParam = button;

        // Broadcast the button press event to all services
        if (ES_PostAll(ThisEvent)) {
          EventDetected = true;
        }
      }

      // Save current state for comparison during the next check
      lastButtonState[button] = currentButtonState[button];
    }

    return EventDetected;
}

/****************************************************************************
 Function
   CheckJoystick

 Returns
   bool: True if a joystick movement event was successfully
         posted, false otherwise

 Description
   Reads the joystick X and Y ADC values to detect
   directional movement.

   Calculates each axis displacement from the ADC center
   and selects the axis with the larger displacement.

   Generates an ES_JOYSTICK event when the joystick exceeds
   the movement threshold while ready.

   Requires both axes to return within the release
   threshold before another movement event can be generated.

 Notes
   Uses separate activation and release thresholds to
   reduce repeated events from small joystick movements.

   Posts one directional event per movement away from center.
****************************************************************************/
bool CheckJoystick(void) {

  // Track whether the joystick has returned to center since its last event
  static bool joystickReady = true;

  // Read the current joystick ADC values
  int16_t x = Joystick_ReadX();
  int16_t y = Joystick_ReadY();

  // Calculate displacement from the neutral joystick position
  int16_t dx = x - JOY_ADC_CENTER;
  int16_t dy = y - JOY_ADC_CENTER;

  // Default to no directional movement
  JoystickDirection_t currentDirection = JOY_CENTER;

  // tracker for new event created
  bool EventDetected = false;

  // Select the axis with the greater displacement
  if (abs(dx) > abs(dy)) {

    // Detect horizontal movement
    if (dx > JOYSTICK_THRESHOLD) {
      currentDirection = JOY_RIGHT;
    } else if (dx < -JOYSTICK_THRESHOLD) {
      currentDirection = JOY_LEFT;
    }
  } else {

    // Detect vertical movement
    if (dy > JOYSTICK_THRESHOLD) {
      currentDirection = JOY_DOWN;
    } else if (dy < -JOYSTICK_THRESHOLD) {
      currentDirection = JOY_UP;
    }
  }

  // Rearm movement detection only when both axes return near center
  if (abs(dx) < JOYSTICK_RELEASE_THRESHOLD && abs(dy) < JOYSTICK_RELEASE_THRESHOLD) {
    joystickReady = true;
  
  // Broadcast the detected direction
  } else if (joystickReady && currentDirection != JOY_CENTER) {
      ES_Event_t ThisEvent;
    ThisEvent.EventType = ES_JOYSTICK;
    ThisEvent.EventParam = currentDirection;
    EventDetected = ES_PostAll(ThisEvent);

    // Require a return to center before the next movement event
    if (EventDetected) {
      joystickReady = false;
    }
  }

  return EventDetected;
}

/****************************************************************************
 Function
   CheckDoor

 Returns
   bool: True if a door state change event was successfully
         posted, false otherwise

 Description
   Monitors the fridge door using the IR sensor.

   Initializes the previous door state on the first check
   without generating an event.

   Detects subsequent changes between open and closed states.

   Posts ES_DOOR_OPEN or ES_DOOR_CLOSED to FridgeService
   and updates the stored state after successful posting.

 Notes
   Assumes the initial door state does not need to generate
   a transition event.
****************************************************************************/
bool CheckDoor(void) {

  // Preserve the initialization flag and previous door state
  static bool initialized = false;
  static bool lastDoorOpen = false;

  // Read the current IR-detected door state
  bool currentDoorOpen = DoorIsOpen();
  bool EventDetected = false;

  // Establish the initial state without generating a transition event
  if (!initialized) {
    lastDoorOpen = currentDoorOpen;
    initialized = true;
    return false;
  }

  // Detect when the door changes between open and closed
    if (currentDoorOpen != lastDoorOpen) {

        DB_printf("\rDoor Status %d\r\n", currentDoorOpen);

        ES_Event_t ThisEvent;

        // Select the event type based on the new door state
        ThisEvent.EventType = currentDoorOpen? ES_DOOR_OPEN : ES_DOOR_CLOSED; 
        ThisEvent.EventParam = 0;

        // Send the door state change to FridgeService
        EventDetected = PostFridgeService(ThisEvent);

        // Save the new state only after successful event posting
        if (EventDetected) {
          lastDoorOpen = currentDoorOpen;
        }
    }

  return EventDetected;
}


