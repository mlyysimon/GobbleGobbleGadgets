
/****************************************************************************
 Module
   TreatService.c

 Description
   State machine managing the treat dispenser of the cooking game.

   Controls the dispenser servo by gradually moving from the
   load position to the drop position, pausing to release the
   treat, and returning to the load position.

   Uses timer-driven movement steps for nonblocking servo control
   and supports interruption during game resets.

 History
   When           Who     What/Why
   -------------- ---     --------
   11/11/26       CG      Start coding
   11/17/26       MS      Merge and edit to fit main code
   11/19/26       MS      Refactoring
****************************************************************************/

/*----------------------------- Include Files -----------------------------*/
// This module
#include "TreatService.h"

// Standard Libraries
#include <stdint.h>
#include <stdbool.h>

// Hardware
#include <xc.h>
#include "PWM_PIC32.h"

// Event & Services Framework
#include "ES_Configure.h"
#include "ES_Framework.h"

// Debugging
#include "dbprintf.h"

/*---------------------------- Module Defines -----------------------------*/

// Servo positions (pulse widths in microseconds)
#define LOAD_US         1900u       // Dispenser loading position
#define DROP_US         500u        // Dispenser release position

// Movement timing (milliseconds)
#define TO_DROP_MS      1000u       // Duration to move to drop position
#define PAUSE_MS        1000u       // Time held at drop position
#define TO_LOAD_MS      150u        // Duration to return to load position
#define STEP_MS         20u         // Interval between position updates

// PWM hardware configuration
#define TREAT_CHANNEL   2           // Output Compare channel OC2
#define TREAT_PIN       PWM_RPB11   // PWM output mapped to RB11

/*--------------------------- Module Variables ----------------------------*/

// Event framework and state machine
static uint8_t MyPriority;
static TreatState_t CurrentState;

// Servo pulse width and movement tracking
static uint16_t CurrentUs;                  // Current commanded pulse width (µs)
static uint16_t StartUs;                    // Pulse width at start of movement (µs)
static uint16_t TargetUs;                   // Target pulse width (µs)
static uint8_t StepNum;                     // Number of movement steps completed
static uint8_t NumSteps;                    // Total movement steps

/*----------------------- Private Function Prototypes ----------------------*/
static void Servo_SetPulseWidth(uint16_t pulseWidth_us);
static void StartMove(uint16_t target_us, uint16_t duration_ms);
static bool StepMove(void);

/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
   Treat_HW_Init

 Returns
   bool: True if PWM configuration succeeds, false otherwise

 Description
   Initializes the PIC32 PWM hardware used to control the
   treat dispenser servo.

   Configures RB11 as a digital output, assigns OC2 to Timer2,
   sets the initial servo pulse width to the load position,
   and maps the PWM output to RB11.

 Notes
   The mixer hardware initialization configures the shared
   PWM timer before this function is called.
****************************************************************************/
bool Treat_HW_Init(void) {

    // Configure treat servo output pin
    LATBbits.LATB11 = 0;
    TRISBbits.TRISB11 = 0;

    // Assign OC2 to Timer2
    if (!PWMSetup_AssignChannelToTimer(TREAT_CHANNEL, _Timer2_)) {
        return false;
    }

    // Start servo at load position
    Servo_SetPulseWidth(LOAD_US);

    // Map PWM output to RB11
    return PWMSetup_MapChannelToOutputPin(TREAT_CHANNEL, TREAT_PIN);
}


/****************************************************************************
 Function
   InitTreatService

 Parameters
   Priority: Service priority assigned by the event framework

 Returns
   bool: True after successful initialization

 Description
   Stores the assigned service priority and initializes
   the treat state machine to TREAT_IDLE.

   Resets the tracked servo position to the loading position
   and prints an initialization message to the debug terminal.
****************************************************************************/
bool InitTreatService(uint8_t Priority) {
    MyPriority = Priority;
    CurrentState = TREAT_IDLE;
    CurrentUs = LOAD_US;

    DB_printf("Treat Initialized!\r\n");

    return true;
}

/****************************************************************************
 Function
   PostTreatService

 Parameters
   ThisEvent: Event to post to the treat service queue

 Returns
   bool: True if successfully queued, false otherwise

 Description
   Posts an event to the treat service's event queue.
****************************************************************************/
bool PostTreatService(ES_Event_t ThisEvent) {
    return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
   RunTreatService

 Parameters
   ThisEvent: Event to process

 Returns
   ES_Event_t: ES_NO_EVENT after processing the event

 Description
   Processes events for the treat dispenser state machine.

   Handles dispense requests, timer-driven servo movement
   between loading and release positions, and the pause
   required to dispense a treat.
****************************************************************************/
ES_Event_t RunTreatService(ES_Event_t ThisEvent) {
    ES_Event_t ReturnEvent;
    ReturnEvent.EventType = ES_NO_EVENT;

    /*--------------------------- State Machine ----------------------------*/

    switch (CurrentState) {

        // Treat dispenser is idle until GameService evaluates a good score
        case TREAT_IDLE:
            switch (ThisEvent.EventType) {

                // GameService requests a treat to be dispensed
                case ES_TREAT_DISPENSE:

                    // Start moving servo to drop position
                    StartMove(DROP_US, TO_DROP_MS);
                    CurrentState = TREAT_MOVING_TO_DROP;

                    DB_printf("Treat moving to drop\r\n");
                    break;

                default:
                    break;
            }
            break;

        // Servo is moving to drop position
        case TREAT_MOVING_TO_DROP:
            switch (ThisEvent.EventType) {

                case ES_TIMEOUT:

                    // Advance servo movement when the step timer expires
                    if (ThisEvent.EventParam == TREAT_STEP_TIMER) {

                        // Once the drop position is reached, begin the release pause
                        if (StepMove()) {
                            ES_Timer_InitTimer(TREAT_PAUSE_TIMER, PAUSE_MS);
                            CurrentState = TREAT_PAUSED_AT_DROP;
                        }
                    }
                    break;

                default:
                    break;
            }
            break;
        
        // Servo is at the drop position and has paused
        case TREAT_PAUSED_AT_DROP:
            switch (ThisEvent.EventType) {

                case ES_TIMEOUT:

                    // Pause timer expired, return the servo back to the load position
                    if (ThisEvent.EventParam == TREAT_PAUSE_TIMER) {
                        StartMove(LOAD_US, TO_LOAD_MS);
                        CurrentState = TREAT_MOVING_TO_LOAD;
                    }
                    break;

                default:
                    break;
            }

            break;
        
        // Servo moving to load position
        case TREAT_MOVING_TO_LOAD:
            switch (ThisEvent.EventType) {

                case ES_TIMEOUT:

                    // Advance servo movement when the step timer expires
                    if (ThisEvent.EventParam == TREAT_STEP_TIMER) {

                        // Once the load position is reached, return to idle state
                        if (StepMove()) {
                            CurrentState = TREAT_IDLE;
                            DB_printf("Treat ready\r\n");
                        }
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

 Returns
   None

 Description
   Converts the requested pulse width from microseconds to
   PWM timer ticks and updates the treat servo's PWM channel.

   Assumes a PWM timer resolution of 2.5 ticks per microsecond
   (0.4 microseconds per tick).
****************************************************************************/
static void Servo_SetPulseWidth(uint16_t pulseWidth_us) {
    PWMOperate_SetPulseWidthOnChannel((uint16_t)((pulseWidth_us * 5) / 2), TREAT_CHANNEL);
}

/****************************************************************************
 Function
   StartMove

 Parameters
   target_us: Target servo pulse width in microseconds
   duration_ms: Requested movement duration in milliseconds

 Description
   Initializes a gradual servo movement from the current
   pulse width to the requested target pulse width.

   Calculates the number of movement steps using STEP_MS,
   resets the step counter, and starts the movement timer.

   Ensures at least one movement step is performed.
****************************************************************************/
static void StartMove(uint16_t target_us, uint16_t duration_ms) {

    // Store the current and target pulse widths
    StartUs = CurrentUs;
    TargetUs = target_us;

    // Reset step counter and calculate total movement steps required to reach target
    StepNum = 0;
    NumSteps = duration_ms / STEP_MS;

    // Ensure at least one step to prevent division by zero during interpolation
    if (NumSteps == 0) {
        NumSteps = 1;
    }

    // Start a timer to schedule the first step
    ES_Timer_InitTimer(TREAT_STEP_TIMER, STEP_MS);
}

/****************************************************************************
 Function
   StepMove

 Returns
   bool: True when the target pulse width is reached,
         false if additional movement steps remain

 Description
   Advances the servo movement by one interpolation step.

   Calculates the next commanded pulse width using linear
   interpolation between the starting and target values.

   Updates the PWM output and schedules another movement
   step if the target has not been reached.
****************************************************************************/
static bool StepMove(void) {
    StepNum++;

    // Interpolate next pulse width
    CurrentUs = StartUs + ((TargetUs - StartUs) * StepNum) / NumSteps;

    // Move the servo to the next pulse width
    Servo_SetPulseWidth((uint16_t)CurrentUs);

    // Check if target pulse width has been reached
    if (StepNum >= NumSteps) {
        return true;
    }

    // If target pulse width has not been reached, schedule next step
    ES_Timer_InitTimer(TREAT_STEP_TIMER, STEP_MS);
    return false;
}

/*------------------------------ End of file ------------------------------*/
