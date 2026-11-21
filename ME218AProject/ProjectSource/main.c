/****************************************************************************
 Module
   main.c

 Description
   Main entry point for the ME218A project application.

   Initializes the PIC32 hardware, SPI communication, LCD displays,
   joystick, buttons, IR sensors, and servo motors.

   Configures all hardware before initializing and running
   the Events and Services Framework.

   Handles framework initialization and runtime errors.
****************************************************************************/
/*----------------------------- Include Files -----------------------------*/

// Standard Libraries
#include <stdbool.h>
#include <assert.h>

// Events and Services Framework
#include "ES_Framework.h"
#include "ES_Port.h"

// Hardware Abstraction Layers
#include "PIC32_SPI_HAL.h"
#include "Joystick_HAL.h"
#include "Button_HAL.h"
#include "LCD_HAL.h"
#include "IR_HAL.h"

// Services with Hardware Initialization
#include "MixerService.h"
#include "TreatService.h"

void main(void)
{
  ES_Return_t ErrorType = Success;

  _HW_PIC32Init(); // basic PIC hardware init

  // SPI Initialization
  SPISetup_BasicConfig(SPI_SPI1);
  SPISetup_SetLeader(SPI_SPI1, SPI_SMP_MID);
  SPISetup_SetBitTime(SPI_SPI1, 100);
  SPISetup_MapSSOutput(SPI_SPI1, SPI_NO_PIN);
  SPISetup_MapSDOutput(SPI_SPI1, SPI_RPB8);
  SPISetup_SetClockIdleState(SPI_SPI1, SPI_CLK_LO);
  SPISetup_SetActiveEdge(SPI_SPI1, SPI_FIRST_EDGE);
  SPISetup_SetXferWidth(SPI_SPI1, SPI_8BIT);
  SPISetEnhancedBuffer(SPI_SPI1, true);
  SPISetup_EnableSPI(SPI_SPI1);

  // LCD Initialization
  LCD_GPIOInit(SPI_RPB9, SPI_RPB12, SPI_RPB13);
  LCD_SoftwareReset();

  // Initialize both displays
  LCD_Init(LCD_KITCHEN);
  LCD_FillScreen(LCD_KITCHEN, 0x0000);
  LCD_Init(LCD_FRIDGE);
  LCD_FillScreen(LCD_FRIDGE, 0x0000);

  // Joystick Initialization
  Joystick_ADCInit();

  // Button Initialization
  Button_Init();

  // IR Initialization
  InitIR();

  // Mixer Servo initialization
  Servo_HW_Init();

  // Treat Dispenser Servo initialization
  if (!Treat_HW_Init()) {
    assert(false);
  }

  // now initialize the Events and Services Framework and start it running
  ErrorType = ES_Initialize(ES_Timer_RATE_1mS);
  if (ErrorType == Success)
  {
    ErrorType = ES_Run();
  }
  //if we got to here, there was an error
  switch (ErrorType)
  {
    case FailedPost:
    {
      ErrorType = 0; // a hack to get a readable assert message
      assert( FailedPost == ErrorType );
      //DB_printf("Failed on attempt to Post\n");
    }
    break;
    case FailedPointer:
    {
      ErrorType = 0; // a hack to get a readable assert message
      assert( FailedPointer  == ErrorType );
//      DB_printf("Failed on NULL pointer\n");
    }
    break;
    case FailedInit:
    {
      ErrorType = 0; // a hack to get a readable assert message
      assert( FailedInit  == ErrorType );
//      DB_printf("Failed Initialization\n");
    }
    break;
    default:
    {
      ErrorType = 0; // a hack to get a readable assert message
      assert( FailedOther  == ErrorType );
//      DB_printf("Other Failure\n");
    }
    break;
  }
  for ( ; ;)
  {
    ;
  }
}

