
#include <xc.h>
#include "PIC32_SPI_HAL.h"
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
#define NUM_COLS 8
#define DELAY_COUNT 100000

static const uint8_t BitReverseTable256[] = 
{
  0x00, 0x80, 0x40, 0xC0, 0x20, 0xA0, 0x60, 0xE0, 0x10, 0x90, 0x50, 0xD0, 0x30, 0xB0, 0x70, 0xF0, 
  0x08, 0x88, 0x48, 0xC8, 0x28, 0xA8, 0x68, 0xE8, 0x18, 0x98, 0x58, 0xD8, 0x38, 0xB8, 0x78, 0xF8, 
  0x04, 0x84, 0x44, 0xC4, 0x24, 0xA4, 0x64, 0xE4, 0x14, 0x94, 0x54, 0xD4, 0x34, 0xB4, 0x74, 0xF4, 
  0x0C, 0x8C, 0x4C, 0xCC, 0x2C, 0xAC, 0x6C, 0xEC, 0x1C, 0x9C, 0x5C, 0xDC, 0x3C, 0xBC, 0x7C, 0xFC, 
  0x02, 0x82, 0x42, 0xC2, 0x22, 0xA2, 0x62, 0xE2, 0x12, 0x92, 0x52, 0xD2, 0x32, 0xB2, 0x72, 0xF2, 
  0x0A, 0x8A, 0x4A, 0xCA, 0x2A, 0xAA, 0x6A, 0xEA, 0x1A, 0x9A, 0x5A, 0xDA, 0x3A, 0xBA, 0x7A, 0xFA,
  0x06, 0x86, 0x46, 0xC6, 0x26, 0xA6, 0x66, 0xE6, 0x16, 0x96, 0x56, 0xD6, 0x36, 0xB6, 0x76, 0xF6, 
  0x0E, 0x8E, 0x4E, 0xCE, 0x2E, 0xAE, 0x6E, 0xEE, 0x1E, 0x9E, 0x5E, 0xDE, 0x3E, 0xBE, 0x7E, 0xFE,
  0x01, 0x81, 0x41, 0xC1, 0x21, 0xA1, 0x61, 0xE1, 0x11, 0x91, 0x51, 0xD1, 0x31, 0xB1, 0x71, 0xF1,
  0x09, 0x89, 0x49, 0xC9, 0x29, 0xA9, 0x69, 0xE9, 0x19, 0x99, 0x59, 0xD9, 0x39, 0xB9, 0x79, 0xF9, 
  0x05, 0x85, 0x45, 0xC5, 0x25, 0xA5, 0x65, 0xE5, 0x15, 0x95, 0x55, 0xD5, 0x35, 0xB5, 0x75, 0xF5,
  0x0D, 0x8D, 0x4D, 0xCD, 0x2D, 0xAD, 0x6D, 0xED, 0x1D, 0x9D, 0x5D, 0xDD, 0x3D, 0xBD, 0x7D, 0xFD,
  0x03, 0x83, 0x43, 0xC3, 0x23, 0xA3, 0x63, 0xE3, 0x13, 0x93, 0x53, 0xD3, 0x33, 0xB3, 0x73, 0xF3, 
  0x0B, 0x8B, 0x4B, 0xCB, 0x2B, 0xAB, 0x6B, 0xEB, 0x1B, 0x9B, 0x5B, 0xDB, 0x3B, 0xBB, 0x7B, 0xFB,
  0x07, 0x87, 0x47, 0xC7, 0x27, 0xA7, 0x67, 0xE7, 0x17, 0x97, 0x57, 0xD7, 0x37, 0xB7, 0x77, 0xF7, 
  0x0F, 0x8F, 0x4F, 0xCF, 0x2F, 0xAF, 0x6F, 0xEF, 0x1F, 0x9F, 0x5F, 0xDF, 0x3F, 0xBF, 0x7F, 0xFF
};

/*------------------------------ Module Types -----------------------------*/
// this union definition assumes that the display is made up of 4 modules
// 4 modules x 8 bits/module = 32 bits total
// this union allows us to easily scroll the whole buffer, using the uint32_t
// while picking out the individual bytes to send them to the controllers
typedef union{
    uint32_t FullRow;
    uint8_t ByBytes[NUM_MODULES];
}DM_Row_t;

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

    DM_Row_t rowPattern;

    // Choose to send pattern to bottom row of display
    uint16_t rowAddress = 0x0100;

    while(1) {
        rowPattern.FullRow = 0x00000001;

        // Iterate through each column of the display
        for (int8_t position = 0; position < NUM_MODULES * NUM_COLS; position++) {

            // Send the current row pattern to all modules
            for (int8_t module = 0; module < NUM_MODULES; module++) {

                // Reverse the bits of the current byte pattern for the display
                uint8_t pattern = BitReverseTable256[rowPattern.ByBytes[module]];

                // Prepare the command to send to selected row of the display
                uint16_t command = rowAddress | pattern;
                
                // Send the command, waiting for completion on the fourth transmission
                if (module == NUM_MODULES - 1) {
                    SPIOperate_SPI1_Send16Wait(command);
                } else {
                    SPIOperate_SPI1_Send16(command);
                }
            }

            // Introduce a delay before moving to the next column
            for (int32_t delayCount = 0; delayCount < DELAY_COUNT; delayCount++) {
                    // do nothing
            }
            
            // Shift the pattern to move one position to the left
            rowPattern.FullRow <<= 1;
        }   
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



