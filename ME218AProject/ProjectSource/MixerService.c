

/****************************************************************************
 Module
   Mixer.c

  For Continuous Servo

   Timer2/3 run at PBClk/8 = 2.5 MHz, so
   1 tick = 0.4 us, 1 ms = 2500 ticks, and the default period is 20 ms
   (50000 ticks)
****************************************************************************/

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>

#include "ES_Configure.h"
#include "ES_Framework.h"
#include "ES_Timers.h"
#include "dbprintf.h"

#include "MixerService.h"
#include "Button_HAL.h"
#include "PWM_PIC32.h"


#define SERVO_BUTTON     BTN_MIXER  // button that triggers the servo to move
#define SPIN_TIME     5000u          // how long the servo moves
#define SPIN_US       3000u         // pulse width for full speed
#define STOP_US       1500u         // pulse width for stop

#define MIXER_CHANNEL   1         // OC1
#define MIXER_PIN       PWM_RPB3  // RB3 is a legal OC1 pin

#define MIXER_TIMER 14


typedef enum {
  Idle, Spinning 
} ServoState_t;

static uint8_t      MyPriority;
static ServoState_t CurrentState = Idle;


static void Servo_SetPulseWidth(uint16_t pulseWidth_us)
{
  PWMOperate_SetPulseWidthOnChannel((uint16_t)((pulseWidth_us * 5)/ 2), MIXER_CHANNEL);
}


static void Servo_HW_Init(void)
{
  LATBbits.LATB3   = 0;
  TRISBbits.TRISB3 = 0;
  ANSELBbits.ANSB3 = 0;


  PWMSetup_BasicConfig(1);                              // OC1, Timer2, 20 ms
  PWMSetup_AssignChannelToTimer(MIXER_CHANNEL, _Timer2_);
  Servo_SetPulseWidth(STOP_US); // home position
  PWMSetup_MapChannelToOutputPin(MIXER_CHANNEL, MIXER_PIN); 
}



bool InitMixerService(uint8_t Priority)
{
  ES_Event_t ThisEvent;
  MyPriority = Priority;

  Servo_HW_Init();

  ThisEvent.EventType = ES_INIT;
  return ES_PostToService(MyPriority, ThisEvent);
}



bool PostMixerService(ES_Event_t ThisEvent)
{
  return ES_PostToService(MyPriority, ThisEvent);
}




ES_Event_t RunMixerService(ES_Event_t ThisEvent)
{
  ES_Event_t ReturnEvent;
  ReturnEvent.EventType = ES_NO_EVENT;

  switch (CurrentState)
  {
    case Idle:
      if (ThisEvent.EventType == ES_BUTTON &&
          ThisEvent.EventParam == BTN_MIXER)
      {
        Servo_SetPulseWidth(SPIN_US);
        ES_Timer_InitTimer(MIXER_TIMER,  SPIN_TIME);
        CurrentState = Spinning;
        DB_printf("Servo: spinning\r\n");
      }
      break;

    case Spinning:
      if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == MIXER_TIMER)
      {
        Servo_SetPulseWidth(STOP_US);
        CurrentState = Idle;
        DB_printf("Servo: stopped\r\n");
      }
      break;
  }
  return ReturnEvent;
}

#if 0


/****************************************************************************
 Module
   MixerService.c

 Description
    Back and forth movement
****************************************************************************/
#include <xc.h>
#include <stdint.h>
#include <stdbool.h>

#include "ES_Configure.h"
#include "ES_Framework.h"
#include "ES_Timers.h"
#include "dbprintf.h"

#include "MixerService.h"
#include "Button_HAL.h"
#include "PWM_PIC32.h"

/*----------------------------- Tunables ----------------------------------*/
// RA2 is index 3 (BTN_OVEN_START) in the Button_HAL.c you uploaded. If you
// renamed or reordered the buttons, point this at whichever one is on RA2.
#define SERVO_BUTTON     BTN_OVEN_START

#define HOME          500u           // start angle
#define TARGET        2500u          // end angle
#define STEP_TIME         500u          // time for each round
#define MIX_TIME      5000u          // time for mixer to complete cycle

#define SERVO_CHANNEL    1              // OC1
#define SERVO_PIN        PWM_RPB3

#define SERVO_TIMER      13             //  timer for direction change
#define MIXER_TIMER      14              // timer for mixing duration


typedef enum { Idle, Sweeping } ServoState_t;

static uint8_t      MyPriority;
static ServoState_t CurrentState = Idle;
static int8_t       Dir   = +1;         // +1 toward TARGET, -1 toward HOME

/*---------------------------- Private helpers -----------------------------*/
// library ticks are 0.4 us, so ticks = us * 2.5
static void Servo_SetPulseWidth(uint16_t pulseWidth_us)
{
  PWMOperate_SetPulseWidthOnChannel((uint16_t)((pulseWidth_us * 5) / 2),
                                    SERVO_CHANNEL);
}

static void Servo_HW_Init(void)
{
  // (For RB3, RA0 or RB13 also clear the matching ANSEL bit.)
  LATBbits.LATB3   = 0;
  TRISBbits.TRISB3 = 0;
  ANSELBbits.ANSB3 = 0;

  PWMSetup_BasicConfig(1);                                  // OC1, Timer2, 20 ms
  PWMSetup_AssignChannelToTimer(SERVO_CHANNEL, _Timer2_);
  Servo_SetPulseWidth(HOME);                             // start at home
  PWMSetup_MapChannelToOutputPin(SERVO_CHANNEL, SERVO_PIN); // do this last
}

/*------------------------------ Public code -------------------------------*/
bool InitMixerService(uint8_t Priority)
{
  ES_Event_t ThisEvent;
  MyPriority = Priority;
  Servo_HW_Init();
  ThisEvent.EventType = ES_INIT;
  return ES_PostToService(MyPriority, ThisEvent);
}

bool PostMixerService(ES_Event_t ThisEvent)
{
  return ES_PostToService(MyPriority, ThisEvent);
}

ES_Event_t RunMixerService(ES_Event_t ThisEvent)
{
  ES_Event_t ReturnEvent;
  ReturnEvent.EventType = ES_NO_EVENT;

  switch (CurrentState)
  {
    case Idle:
      if (ThisEvent.EventType == ES_BUTTON &&
          ThisEvent.EventParam == BTN_MIXER)
      {
        Servo_SetPulseWidth(HOME);
        ES_Timer_InitTimer(SERVO_TIMER, STEP_TIME);        // start step timer
        ES_Timer_InitTimer(MIXER_TIMER, MIX_TIME);    // start total timer
        CurrentState = Sweeping;
        DB_printf("Mixer: sweeping\r\n");
      }
      break;

      case Sweeping:
      if (ThisEvent.EventType == ES_TIMEOUT)
      {
        if (ThisEvent.EventParam == SERVO_TIMER && Dir == +1)
        {
          Servo_SetPulseWidth(TARGET);
          ES_Timer_InitTimer(SERVO_TIMER, STEP_TIME);
          Dir = -1;
        }
        else if (ThisEvent.EventParam == SERVO_TIMER && Dir == -1)
        {
          Servo_SetPulseWidth(HOME);
          ES_Timer_InitTimer(SERVO_TIMER, STEP_TIME);
          Dir = +1;
        }
        else if (ThisEvent.EventParam == MIXER_TIMER)
        {
          Servo_SetPulseWidth(HOME);
          ES_Timer_StopTimer(SERVO_TIMER);
          CurrentState = Idle;
          DB_printf("Mixer: done\r\n");
        }
      }
      break;
    }

  return ReturnEvent;
}

#endif