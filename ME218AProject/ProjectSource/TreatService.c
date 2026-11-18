/****************************************************************************
 Module
   TreatService.c

 Description
   Treat dispenser servo (positional) on OC2. One trigger = one cycle:
     LOAD --(slow)--> DROP --(pause)--> LOAD --(return)--> idle
   The speed of each move is set by how long the move takes: the pulse width
   is stepped a little every 20 ms, so a longer duration = a slower servo.

   NOTE: PWMSetup_BasicConfig(2) must be called ONCE (it is in
   MixerService). This file does not call it, because calling it again
   would reset the other channel.
****************************************************************************/
#include <xc.h>
#include <stdint.h>
#include <stdbool.h>

#include "ES_Configure.h"
#include "ES_Framework.h"
#include "ES_Timers.h"
#include "dbprintf.h"

#include "TreatService.h"
#include "Button_HAL.h"
#include "PWM_PIC32.h"
#include "Result.h"


/*----------------------------- Tunables ----------------------------------*/
#define TREAT_BUTTON     BTN_CONFIRM    // <-- placeholder trigger, change it

#define LOAD_US          1900u           // rest/load angle (from the TREAT test)
#define DROP_US          500u          // drop angle
#define TO_DROP_MS       3000u          // time to move LOAD -> DROP (bigger = slower)
#define PAUSE_MS         1000u          // wait at DROP
#define TO_LOAD_MS       150u          // time to move DROP -> LOAD
#define STEP_MS          20u            // one update per 20 ms PWM frame

#define TREAT_CHANNEL    2           // OC2
#define TREAT_PIN        PWM_RPB11      // OC2-legal: RPA1,RPB1,RPB5,RPB8,RPB11

// ES timer numbers; route both to PostTreatService in ES_Configure.h
#define STEP_TIMER       9
#define PAUSE_TIMER      8

typedef enum { Idle, MovingToDrop, PausedAtDrop, MovingToLoad } TreatState_t;

static uint8_t      MyPriority;
static TreatState_t CurrentState = Idle;
static int32_t      CurrentUs = LOAD_US;    // where the servo is now
static int32_t      StartUs, TargetUs;
static uint32_t     StepNum, NumSteps;

/*---------------------------- Private helpers -----------------------------*/
// library ticks are 0.4 us, so ticks = us * 2.5
static void Servo_SetPulseWidth(uint16_t pulseWidth_us)
{
  PWMOperate_SetPulseWidthOnChannel((uint16_t)((pulseWidth_us * 5) / 2),
                                    TREAT_CHANNEL);
}

// begin a slow move from wherever the servo is to target, taking duration_ms
static void StartMove(uint32_t target_us, uint32_t duration_ms)
{
  StartUs  = CurrentUs;
  TargetUs = (int32_t)target_us;
  StepNum  = 0;
  NumSteps = duration_ms / STEP_MS;
  if (NumSteps == 0) { NumSteps = 1; }
  ES_Timer_InitTimer(STEP_TIMER, STEP_MS);
}

// advance one step; returns true when the move has finished
static bool StepMove(void)
{
  StepNum++;
  CurrentUs = StartUs +
              ((TargetUs - StartUs) * (int32_t)StepNum) / (int32_t)NumSteps;
  Servo_SetPulseWidth((uint16_t)CurrentUs);

  if (StepNum >= NumSteps)
  {
    return true;                                    // arrived
  }
  ES_Timer_InitTimer(STEP_TIMER, STEP_MS);          // keep stepping
  return false;
}

static void Servo_HW_Init(void)
{
  LATBbits.LATB8   = 0;
  TRISBbits.TRISB8 = 0;                             

  PWMSetup_AssignChannelToTimer(TREAT_CHANNEL, _Timer2_);
  Servo_SetPulseWidth(LOAD_US);                     // start at load position
  PWMSetup_MapChannelToOutputPin(TREAT_CHANNEL, TREAT_PIN);   // do this last
}

/*------------------------------ Public code -------------------------------*/
bool InitTreatService(uint8_t Priority)
{
  ES_Event_t ThisEvent;
  MyPriority = Priority;
  Servo_HW_Init();
  ThisEvent.EventType = ES_INIT;
  return ES_PostToService(MyPriority, ThisEvent);
}




bool PostTreatService(ES_Event_t ThisEvent)
{
  return ES_PostToService(MyPriority, ThisEvent);
}




ES_Event_t RunTreatService(ES_Event_t ThisEvent)
{
  ES_Event_t ReturnEvent;
  ReturnEvent.EventType = ES_NO_EVENT;

  switch (CurrentState)
  {
    case Idle:
      if (ThisEvent.EventType == ES_OVEN_RESULT &&
          ThisEvent.EventParam == RESULT_GREEN)
      {
        StartMove(DROP_US, TO_DROP_MS);
        CurrentState = MovingToDrop;
        DB_printf("Treat: moving to drop\r\n");
      }
      break;

    case MovingToDrop:
      if (ThisEvent.EventType == ES_TIMEOUT &&
          ThisEvent.EventParam == STEP_TIMER)
      {
        if (StepMove())
        {
          ES_Timer_InitTimer(PAUSE_TIMER, PAUSE_MS);
          CurrentState = PausedAtDrop;
        }
      }
      break;

    case PausedAtDrop:
      if (ThisEvent.EventType == ES_TIMEOUT &&
          ThisEvent.EventParam == PAUSE_TIMER)
      {
        StartMove(LOAD_US, TO_LOAD_MS);
        CurrentState = MovingToLoad;
      }
      break;

    case MovingToLoad:
      if (ThisEvent.EventType == ES_TIMEOUT &&
          ThisEvent.EventParam == STEP_TIMER)
      {
        if (StepMove())
        {
          CurrentState = Idle;
          DB_printf("Treat: ready\r\n");
        }
      }
      break;
  }
  return ReturnEvent;
}
