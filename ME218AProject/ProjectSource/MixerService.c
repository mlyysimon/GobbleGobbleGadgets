
/****************************************************************************
 Module
   MixerService.c

 Description
   This is the Mixer sub-service for the ME218A Project

 Notes

 History
 When           Who     What/Why
 -------------- ---     --------
 11/17/26      MS      Start coding
****************************************************************************/

/*----------------------------- Include Files -----------------------------*/
// This module
#include "../ProjectHeaders/GameService.h"
#include "../ProjectHeaders/MixerService.h"

// Hardware
#include <xc.h>
#include <stdint.h>
#include <stdbool.h>

// Event & Services Framework
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "ES_Timers.h"
#include "dbprintf.h"
#include "../Button_HAL.h"
#include "../ProjectHeaders/PWM_PIC32.h"

/*---------------------------- Module Defines -----------------------------*/
#define SERVO_BUTTON  BUTTON_MIXER   // button that starts mixer
#define SPIN_TIME     5000u       // 5 seconds
#define SPIN_US       2000u       // pulse width for full speed
#define STOP_US       1500u       // pulse width for stop

#define MIXER_CHANNEL 1           // OC1
#define MIXER_PIN     PWM_RPB3    // RB3

/*--------------------------- Module Variables ----------------------------*/
// module level Priority variable
static uint8_t MyPriority;
static MixerState_t CurrentState;

// Private Function Prototypes
static void Servo_SetPulseWidth(uint16_t pulseWidth_us);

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
        MIXER_CHANNEL
    );
}

/****************************************************************************
 Function
   Servo_HW_Init

 Description
   Initializes the PWM hardware for the mixer servo
****************************************************************************/
void Servo_HW_Init(void) {

    // Configure servo output pin
    LATBbits.LATB3 = 0;
    TRISBbits.TRISB3 = 0;
    ANSELBbits.ANSB3 = 0;

    // Configure PWM channels with 20ms period
    PWMSetup_BasicConfig(2);

    // Assign OC1 to Timer2
    PWMSetup_AssignChannelToTimer(MIXER_CHANNEL, _Timer2_);

    // Set servo to stopped position
    Servo_SetPulseWidth(STOP_US);

    // Map PWM output to RB3
    PWMSetup_MapChannelToOutputPin(MIXER_CHANNEL, MIXER_PIN);
}

/****************************************************************************
 Function
   InitMixerService

 Description
   Initializes the mixer state machine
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

 Description
   Posts an event to the mixer service queue
****************************************************************************/
bool PostMixerService(ES_Event_t ThisEvent) {
    return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
   RunMixerService

 Description
   Runs the mixer state machine
****************************************************************************/
ES_Event_t RunMixerService(ES_Event_t ThisEvent) {

    ES_Event_t ReturnEvent;
    ReturnEvent.EventType = ES_NO_EVENT; // assume no errors

    // if received instruction to reset, move back to mixer inactive state and stop servo
    if (ThisEvent.EventType == ES_MOVE_STATE &&
        ThisEvent.EventParam == MIXER_INACTIVE) {

        Servo_SetPulseWidth(STOP_US);
        ES_Timer_StopTimer(MIXER_TIMER);
        CurrentState = MIXER_INACTIVE;
    }

    switch (CurrentState) {

        case MIXER_INACTIVE:
            switch (ThisEvent.EventType) {

                case ES_MOVE_STATE:

                    DB_printf("\rIn Mixer WAIT START state\r\n");
                    // from main game state, ready to start mixer
                    if (ThisEvent.EventParam == MIXER_WAIT_START) {
                        CurrentState = MIXER_WAIT_START;
                    }
                    break;

                default:
                    break;
            }

            break;

        case MIXER_WAIT_START:
            switch (ThisEvent.EventType) {

                // User presses mixer button
                case ES_BUTTON:

                    if (ThisEvent.EventParam == SERVO_BUTTON) {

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

        case MIXER_SPINNING:
            switch (ThisEvent.EventType) {

                case ES_TIMEOUT:

                    // Mixing time is finished
                    if (ThisEvent.EventParam == MIXER_TIMER) {

                        // Stop the servo
                        Servo_SetPulseWidth(STOP_US);
                        ES_Timer_StopTimer(MIXER_TIMER);

                        // Move back to inactive state
                        CurrentState = MIXER_INACTIVE;

                        DB_printf("Mixer stopped\r\n");

                        // Tell main game to move to oven state
                        ES_Event_t MixerEvent;
                        MixerEvent.EventType = ES_MOVE_STATE;
                        MixerEvent.EventParam = GAME_OVEN;
                        PostGameService(MixerEvent);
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
