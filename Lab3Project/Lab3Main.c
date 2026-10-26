
#include <xc.h>
#include "PIC32_SPI_HAL.h"
#include "DM_Display.h"
// PIC32MX170F256B Configuration Bit Settings for ME218 operating at 40MHz from internal fast oscillator (8Mhz)

// 'C' source line config statements

// DEVCFG3
#pragma config USERID = 0xFFFF          // Enter Hexadecimal value (Enter Hexadecimal value)
#pragma config PMDL1WAY = OFF           // Peripheral Module Disable Configuration (Allow multiple reconfigurations)
#pragma config IOL1WAY = OFF            // Peripheral Pin Select Configuration (Allow multiple reconfigurations)

// DEVCFG2
#pragma config FPLLIDIV = DIV_2         // PLL Input Divider (2x Divider)
#pragma config FPLLMUL = MUL_20         // PLL Multiplier (20x Multiplier)
#pragma config FPLLODIV = DIV_2         // System PLL Output Clock Divider (PLL Divide by 2)

// DEVCFG1
#pragma config FNOSC = FRCPLL           // Oscillator Selection Bits (Fast RC Osc with PLL)
#pragma config FSOSCEN = OFF            // Secondary Oscillator Enable (Disabled)
#pragma config IESO = OFF               // Internal/External Switch Over (Disabled)
#pragma config POSCMOD = OFF            // Primary Oscillator Configuration (Primary osc disabled)
#pragma config OSCIOFNC = OFF           // CLKO Output Signal Active on the OSCO Pin (Disabled)
#pragma config FPBDIV = DIV_2           // Peripheral Clock Divisor (Pb_Clk is Sys_Clk/2)
#pragma config FCKSM = CSDCMD           // Clock Switching and Monitor Selection (Clock Switch Disable, FSCM Disabled)
#pragma config WDTPS = PS1048576        // Watchdog Timer Postscaler (1:1048576)
#pragma config WINDIS = OFF             // Watchdog Timer Window Enable (Watchdog Timer is in Non-Window Mode)
#pragma config FWDTEN = OFF             // Watchdog Timer Enable (WDT Disabled (SWDTEN Bit Controls))
#pragma config FWDTWINSZ = WINSZ_25     // Watchdog Timer Window Size (Window Size is 25%)

// DEVCFG0
#pragma config JTAGEN = OFF             // JTAG Enable (JTAG Disabled)
#pragma config ICESEL = ICS_PGx1        // ICE/ICD Comm Channel Select (Communicate on PGEC1/PGED1)
#pragma config PWP = OFF                // Program Flash Write Protect (Disable)
#pragma config BWP = OFF                // Boot Flash Write Protect bit (Protection Disabled)
#pragma config CP = OFF                 // Code Protect (Protection Disabled)

// #pragma config statements should precede project file includes.
// Use project enums instead of #define for ON and OFF.

// Constants
#define NUM_MODULES 4
#define NUM_ROWS 8

//	Function Prototypes
int main(void);
static void SendCmdToAllModules(uint16_t command);

int main(void) {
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
    SendCmdToAllModules(0x0C00);                                        // Send shutdown command
    SendCmdToAllModules(0x0900);                                        // Disable Code B decoding
    SendCmdToAllModules(0x0B07);                                        // Enable scanning for all digits (rows)
    SendCmdToAllModules(0x0A00);                                        // Set the brightness to minimum

    // Ensure a blank display
    for (int8_t row = 1; row <= NUM_ROWS; row++) {
        SendCmdToAllModules((row << 8) | 0x00);                         // Clear the specified row on all modules
    }

    // Exit shutdown mode
    SendCmdToAllModules(0x0C01);

    // Light up the rightmost LED on the first row of the fourth module
    // Hexcode found 
    SPIOperate_SPI1_Send16(0x0180);

    // Leave the remaining modules' last LED off
    SPIOperate_SPI1_Send16(0x0100);
    SPIOperate_SPI1_Send16(0x0100);
    SPIOperate_SPI1_Send16Wait(0x0100);

    while(1) {
        // Do Nothing
    }
}

/*-------------------------PRIVATE HELPER FUNCTIONS-------------------------*/

/****************************************************************************
 Function
    SendCmdToAllModules

 Description
   Sends the specified command to all connected SPI modules. This function 
   iterates through each module and sends the command, ensuring the last 
   module's transmission waits for completion.
****************************************************************************/
static void SendCmdToAllModules(uint16_t command) {
    for (int8_t module = 0; module < NUM_MODULES - 1; module++) {
        SPIOperate_SPI1_Send16(command);
    }
    SPIOperate_SPI1_Send16Wait(command);
}



