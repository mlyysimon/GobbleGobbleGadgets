/****************************************************************************
 Module
   EventCheckers.h

 Description
   Public interface for the GobbleGobbleGadgets event checkers.

   Declares functions that detect terminal keystrokes, button
   presses, joystick movements, and fridge door state changes.

   These functions generate events for the Events and
   Services Framework.
****************************************************************************/

#ifndef EventCheckers_H
#define EventCheckers_H

/*----------------------------- Include Files -----------------------------*/
#include <stdbool.h>

/*------------------------- Function Prototypes ---------------------------*/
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
bool CheckButton(void);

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
bool CheckJoystick(void);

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
bool CheckDoor(void);

#endif /* EventCheckers_H */
