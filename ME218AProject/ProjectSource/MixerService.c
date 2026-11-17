/****************************************************************************
 Module
   ServoService.c

 Description
   Hobby servo driven through the course PWM_PIC32 library.
   Button press -> servo sweeps for MOVE_TIME_MS -> servo stops.

 Library facts (PWM_PIC32.c): Timer2/3 run at PBClk/8 = 2.5 MHz, so
   1 tick = 0.4 us, 1 ms = 2500 ticks, and the default period is 20 ms
   (50000 ticks), which is exactly what a servo wants.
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
#include "GameService.h"


#define SERVO_BUTTON     BTN_MIXER  // button that triggers the servo to move
#define SPIN_TIME     5000u          // how long the servo moves
#define SPIN_US       2000u         // pulse width for full speed
#define STOP_US       1500u         // pulse width for stop

#define MIXER_CHANNEL   1         // OC1
#define MIXER_PIN       PWM_RPB3  // RB3 is a legal OC1 pin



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


  PWMSetup_BasicConfig(2);                              // OC1, Timer2, 20 ms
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

  if (ThisEvent.EventType == ES_GAME_RESET) {
    Servo_SetPulseWidth(STOP_US);          // stop the motor
    ES_Timer_StopTimer(MIXER_TIMER);
    CurrentState = Idle;
    return ReturnEvent;
  }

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
        PostGameService(ThisEvent);
      }
      break;
  }
  return ReturnEvent;

}


