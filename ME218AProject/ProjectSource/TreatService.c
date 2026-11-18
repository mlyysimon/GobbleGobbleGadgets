
/****************************************************************************
 Module
   TreatService.c

 Description
   This is the Treat sub-service for the ME218A Project

   Controls the treat dispenser servo by moving from load to drop,
   pausing, and returning to load.

 Notes

 History
 When           Who     What/Why
 -------------- ---     --------
 11/17/26      MS      Start coding
****************************************************************************/

/*----------------------------- Include Files -----------------------------*/
// This module
#include "../ProjectHeaders/TreatService.h"

// Hardware
#include <xc.h>
#include <stdint.h>
#include <stdbool.h>

// Event & Services Framework
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "ES_Timers.h"
#include "dbprintf.h"
#include "../ProjectHeaders/PWM_PIC32.h"

/*---------------------------- Module Defines -----------------------------*/
#define LOAD_US       1900u  // servo load position
#define DROP_US       500u   // servo drop position
#define TO_DROP_MS    1000u  // time to move to drop
#define PAUSE_MS      1000u  // pause at drop position
#define TO_LOAD_MS    150u   // time to return to load
#define STEP_MS       20u    // update every 20ms

#define TREAT_CHANNEL 2      // OC2
#define TREAT_PIN     PWM_RPB11 // RB11

/*--------------------------- Module Variables ----------------------------*/
// module level Priority variable
static uint8_t MyPriority;
static TreatState_t CurrentState;

static int32_t CurrentUs = LOAD_US;
static int32_t StartUs;
static int32_t TargetUs;
static uint32_t StepNum;
static uint32_t NumSteps;

// Private Function Prototypes
static void Servo_SetPulseWidth(uint16_t pulseWidth_us);
static void StartMove(uint32_t target_us, uint32_t duration_ms);
static bool StepMove(void);

/*------------------------------ Module Code ------------------------------*/

/****************************************************************************
 Function
   Servo_SetPulseWidth

 Description
   Converts pulse width from microseconds to PWM timer ticks
****************************************************************************/
static void Servo_SetPulseWidth(uint16_t pulseWidth_us) {

    PWMOperate_SetPulseWidthOnChannel(
        (uint16_t)((pulseWidth_us * 5) / 2),
        TREAT_CHANNEL
    );
}

/****************************************************************************
 Function
   Treat_HW_Init

 Description
   Initializes the PWM hardware for the treat servo.
   PWM basic configuration is already done by the mixer.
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
   StartMove

 Description
   Starts moving the servo toward the target position over a set time
****************************************************************************/
static void StartMove(uint32_t target_us, uint32_t duration_ms) {

    // Save initial and target positions
    StartUs = CurrentUs;
    TargetUs = (int32_t)target_us;

    // Calculate number of steps needed
    StepNum = 0;
    NumSteps = duration_ms / STEP_MS;

    if (NumSteps == 0) {
        NumSteps = 1;
    }

    // Start timer for first movement step
    ES_Timer_InitTimer(TREAT_STEP_TIMER, STEP_MS);
}

/****************************************************************************
 Function
   StepMove

 Description
   Updates servo position by one step, returns true when finished
****************************************************************************/
static bool StepMove(void) {

    StepNum++;

    // Calculate new servo position
    CurrentUs = StartUs +
                ((TargetUs - StartUs) * (int32_t)StepNum) /
                (int32_t)NumSteps;

    Servo_SetPulseWidth((uint16_t)CurrentUs);

    // Check if servo reached target
    if (StepNum >= NumSteps) {
        return true;
    }

    // Keep moving until finished
    ES_Timer_InitTimer(TREAT_STEP_TIMER, STEP_MS);
    return false;
}

/****************************************************************************
 Function
   InitTreatService

 Description
   Initializes the treat state machine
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

 Description
   Posts an event to the treat service queue
****************************************************************************/
bool PostTreatService(ES_Event_t ThisEvent) {
    return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
   RunTreatService

 Description
   Runs the treat state machine
****************************************************************************/
ES_Event_t RunTreatService(ES_Event_t ThisEvent) {

    ES_Event_t ReturnEvent;
    ReturnEvent.EventType = ES_NO_EVENT;

    // if received instruction to reset, stop dispensing
    if (ThisEvent.EventType == ES_MOVE_STATE &&
        ThisEvent.EventParam == TREAT_IDLE) {

        ES_Timer_StopTimer(TREAT_STEP_TIMER);
        ES_Timer_StopTimer(TREAT_PAUSE_TIMER);

        Servo_SetPulseWidth(LOAD_US);
        CurrentUs = LOAD_US;
        CurrentState = TREAT_IDLE;

        return ReturnEvent;
    }

    switch (CurrentState) {

        case TREAT_IDLE:
            switch (ThisEvent.EventType) {

                // Main game awards player a treat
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

        case TREAT_MOVING_TO_DROP:
            switch (ThisEvent.EventType) {

                case ES_TIMEOUT:

                    if (ThisEvent.EventParam == TREAT_STEP_TIMER) {

                        // Move servo one step
                        if (StepMove()) {

                            // Pause after reaching drop position
                            ES_Timer_InitTimer(TREAT_PAUSE_TIMER, PAUSE_MS);
                            CurrentState = TREAT_PAUSED_AT_DROP;
                        }
                    }
                    break;

                default:
                    break;
            }

            break;

        case TREAT_PAUSED_AT_DROP:
            switch (ThisEvent.EventType) {

                case ES_TIMEOUT:

                    if (ThisEvent.EventParam == TREAT_PAUSE_TIMER) {

                        // Return servo to load position
                        StartMove(LOAD_US, TO_LOAD_MS);
                        CurrentState = TREAT_MOVING_TO_LOAD;
                    }
                    break;

                default:
                    break;
            }

            break;

        case TREAT_MOVING_TO_LOAD:
            switch (ThisEvent.EventType) {

                case ES_TIMEOUT:

                    if (ThisEvent.EventParam == TREAT_STEP_TIMER) {

                        // Move servo one step
                        if (StepMove()) {

                            // Return to idle after dispensing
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

/*------------------------------ End of file ------------------------------*/
