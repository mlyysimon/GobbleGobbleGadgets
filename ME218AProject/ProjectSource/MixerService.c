/****************************************************************************
 Module
   MixerService.c

 Description
   State machine managing the mixer phase of the cooking game.

   Handles mixer button events, servo motor activation, and
   timed mixing operations.

   Stops the servo when mixing completes or the game resets,
   and notifies GameService when the mixer phase is complete.

 History
   When           Who     What/Why
   -------------- ---     --------
   11/15/26       XZ      Start coding
   11/17/26       MS      Merge and edit to fit main code
   11/19/26       MS      Refactoring
****************************************************************************/

/*----------------------------- Include Files -----------------------------*/

// This module
#include "MixerService.h"

// Standard Libraries
#include <stdint.h>
#include <stdbool.h>

// PIC32 Hardware
#include <xc.h>

// Event & Services Framework
#include "ES_Configure.h"
#include "ES_Framework.h"

// Game Service
#include "GameService.h"

// Hardware
#include "Button_HAL.h"
#include "PWM_PIC32.h"

// Debugging
#include "dbprintf.h"

/*---------------------------- Module Defines -----------------------------*/

// Mixing duration (milliseconds)
#define SPIN_TIME     5000u         // Servo spinning duration

// PWM pulse widths (microseconds)
#define SPIN_US       2000u         // Pulse width when spinning
#define STOP_US       1500u         // Neutral pulse width to stop servo rotation

// PWM hardware configuration
#define MIXER_CHANNEL 1             // Output compare channel (OC1)
#define MIXER_PIN     PWM_RPB3      // PWM output mapped to RB3

/*--------------------------- Module Variables ----------------------------*/
// Event framework and state machine
static uint8_t MyPriority;
static MixerState_t CurrentState;

/*----------------------- Private Function Prototypes ----------------------*/
static void Servo_SetPulseWidth(uint16_t pulseWidth_us);

/*------------------------------ Module Code ------------------------------*/

/****************************************************************************
 Function
   Servo_HW_Init

 Description
   Initializes the PIC32 PWM hardware used to control the mixer servo.

   Configures RB3 as a digital output, initializes the PWM hardware,
   assigns OC1 to Timer2, and maps the PWM signal to RB3.

   Sets the initial servo pulse width to the neutral value.

 Notes
   Called during hardware initialization before the event
   framework begins processing events.
****************************************************************************/
void Servo_HW_Init(void) {

    // Configure servo output pin
    LATBbits.LATB3 = 0;
    TRISBbits.TRISB3 = 0;
    ANSELBbits.ANSB3 = 0;

    // Configure PWM hardware for mixer servo
    PWMSetup_BasicConfig(2);

    // Assign OC1 to Timer2
    PWMSetup_AssignChannelToTimer(MIXER_CHANNEL, _Timer2_);

    // Set servo to neutral pulse width
    Servo_SetPulseWidth(STOP_US);

    // Map PWM output to RB3
    PWMSetup_MapChannelToOutputPin(MIXER_CHANNEL, MIXER_PIN);
}


/****************************************************************************
 Function
   InitMixerService

 Parameters
   Priority: Service priority assigned by the event framework

 Returns
   bool: True after successful initialization

 Description
   Stores the assigned service priority and initializes the
   mixer state machine to MIXER_INACTIVE.

   Prints an initialization message to the debug terminal.
****************************************************************************/
bool InitMixerService(uint8_t Priority) {
    MyPriority = Priority;
    CurrentState = MIXER_INACTIVE;

    DB_printf("Mixer Initialized!\r\n");

    return true;
}

/****************************************************************************
 Function
   PostMixerService

 Parameters
   ThisEvent: Event to post to the mixer service queue

 Returns
   bool: True if successfully queued, false otherwise

 Description
   Posts an event to the mixer service's event queue.
****************************************************************************/
bool PostMixerService(ES_Event_t ThisEvent) {
    return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
   RunMixerService

 Parameters
   ThisEvent: Event to process

 Returns
   ES_Event_t: ES_NO_EVENT after processing the event

 Description
   Processes events for the mixer state machine.

   Handles mixer activation, button input, timed servo
   operation, and reset requests.

   Stops the servo when mixing completes and posts an event
   to GameService to begin the oven phase.

   Global reset handling occurs before state-specific processing.
****************************************************************************/
ES_Event_t RunMixerService(ES_Event_t ThisEvent) {
    ES_Event_t ReturnEvent;
    ReturnEvent.EventType = ES_NO_EVENT; // assuming no errors

    /*----------------------- Global Event Handlers ------------------------*/

    // On reset, stop mixer servo and timers, and return to inactive state.
    if (ThisEvent.EventType == ES_MOVE_STATE && ThisEvent.EventParam == MIXER_INACTIVE) {
        Servo_SetPulseWidth(STOP_US);
        ES_Timer_StopTimer(MIXER_TIMER);
        CurrentState = MIXER_INACTIVE;
    }

    /*--------------------------- State Machine ----------------------------*/

    switch (CurrentState) {

        // Mixer is inactive until GameService begins mixer phase
        case MIXER_INACTIVE:
            switch (ThisEvent.EventType) {

                // GameService requests the mixer phase to begin
                case ES_MOVE_STATE:
                    if (ThisEvent.EventParam == MIXER_WAIT_START) {
                        CurrentState = MIXER_WAIT_START;
                    }
                    break;

                default:
                    break;
            }
            break;

        // Wait for user to press mixer button
        case MIXER_WAIT_START:
            switch (ThisEvent.EventType) {

                case ES_BUTTON:

                    // User presses mixer button
                    if (ThisEvent.EventParam == BUTTON_MIXER) {

                        // Start spinning the servo
                        Servo_SetPulseWidth(SPIN_US);

                        // Start timer for mixing duration
                        ES_Timer_InitTimer(MIXER_TIMER, SPIN_TIME);

                        // Move to spinning state
                        CurrentState = MIXER_SPINNING;
                        DB_printf("Mixer spinning\r\n");
                    }
                    break;

                default:
                    break;
            }
            break;

        // Mixer servo is spinning
        case MIXER_SPINNING:
            switch (ThisEvent.EventType) {

                case ES_TIMEOUT:

                    // Mixing duration has elapsed; stop the servo and return to inactive
                    if (ThisEvent.EventParam == MIXER_TIMER) {

                        // Stop the servo
                        Servo_SetPulseWidth(STOP_US);

                        // Move back to inactive state
                        CurrentState = MIXER_INACTIVE;
                        DB_printf("Mixer stopped\r\n");

                        // Notify GameService that mixing is complete and the oven phase can begin.
                        ES_Event_t GameEvent;
                        GameEvent.EventType = ES_MOVE_STATE;
                        GameEvent.EventParam = GAME_OVEN;
                        PostGameService(GameEvent);
                    }
                    break;

                default:
                    break;
            }
            break;

        default:
            break;
    }

    return ReturnEvent;
}

/*---------------------------- Private Helpers ----------------------------*/
/****************************************************************************
 Function
   Servo_SetPulseWidth

 Parameters
   pulseWidth_us: Desired PWM high pulse duration in microseconds

 Description
   Converts the requested pulse width from microseconds to
   PWM timer ticks and updates the mixer servo's PWM channel.

   Assumes a PWM timer resolution of 2.5 ticks per microsecond
   (0.4 microseconds per tick).
****************************************************************************/
static void Servo_SetPulseWidth(uint16_t pulseWidth_us) {

    PWMOperate_SetPulseWidthOnChannel(
        (uint16_t)((pulseWidth_us * 5) / 2),
        MIXER_CHANNEL
    );
}

/*------------------------------ End of file ------------------------------*/
