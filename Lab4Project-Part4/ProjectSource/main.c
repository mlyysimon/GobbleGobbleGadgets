/****************************************************************************
 Module
     main.c
 Description
     starter main() function for Events and Services Framework applications
 Notes

*****************************************************************************/
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <assert.h>

#include "ES_Configure.h"
#include "ES_Framework.h"
#include "ES_Port.h"
#include "PIC32_SPI_HAL.h"
#include "DM_Display.h"


void main(void) {
  ES_Return_t ErrorType = Success;

  _HW_PIC32Init(); // basic PIC hardware init

  // Configuring SPI
    SPISetup_BasicConfig(SPI_SPI1);                                 // Disable SPI, configure basic settings first
    SPISetup_SetLeader(SPI_SPI1, SPI_SMP_MID);          // Leader mode, with sample phase in the middle
    SPISetup_SetBitTime(SPI_SPI1, 10000);       // Set the SPI bit time to 10000 ns (100 kHz)
    SPISetup_MapSSOutput(SPI_SPI1, SPI_RPA0);             // Map SS1 to RA0
    SPISetup_MapSDOutput(SPI_SPI1, SPI_RPA1);             // Map SD01 to RA1
    SPISetup_SetClockIdleState(SPI_SPI1, SPI_CLK_HI);   // Set the clock idle state to high
    SPISetup_SetActiveEdge(SPI_SPI1, SPI_SECOND_EDGE);   // Set the active clock edge to the second edge
    SPISetup_SetXferWidth(SPI_SPI1, SPI_16BIT);          // Set the transfer width to 16 bits
    SPISetEnhancedBuffer(SPI_SPI1, true);               // Enable the enhanced buffer
    SPISetup_EnableSPI(SPI_SPI1);                                   // Enable the SPI module

  // Initialize display
    while (!DM_TakeInitDisplayStep());

  // initialize the Events and Services Framework and start it running
  ErrorType = ES_Initialize(ES_Timer_RATE_1mS);
  
  if (ErrorType == Success) {
    ErrorType = ES_Run();
  }

  //if we got to here, there was an error
  switch (ErrorType) {
    case FailedPost: {
      ErrorType = 0; // a hack to get a readable assert message
      assert( FailedPost == ErrorType );
      //DB_printf("Failed on attempt to Post\n");
    }
    break;

    case FailedPointer: {
      ErrorType = 0; // a hack to get a readable assert message
      assert( FailedPointer  == ErrorType );
      //DB_printf("Failed on NULL pointer\n");
    }
    break;

    case FailedInit: {
      ErrorType = 0; // a hack to get a readable assert message
      assert( FailedInit  == ErrorType );
      //DB_printf("Failed Initialization\n");
    }
    break;

    default: {
      ErrorType = 0; // a hack to get a readable assert message
      assert( FailedOther  == ErrorType );
      //DB_printf("Other Failure\n");
    }
    break;
  }

  // run continuously
  for (;;) {;}
}

