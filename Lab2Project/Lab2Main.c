
#include <xc.h>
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


//	Function Prototypes
int main(void);

# if 0
int main(void) {

    // Disable the analog function for SPI pins
    ANSELAbits.ANSA0 = 0;       // Set RA0 (SS) as digital
    ANSELAbits.ANSA1 = 0;       // Set RA1 (SDO) as digital 
    ANSELBbits.ANSB14 = 0;      // Set RB14 (SCK) as digital

    TRISAbits.TRISA0 = 0;       // RA0 (SS) as output
    TRISAbits.TRISA1 = 0;       // RA1 (SDO) as output
    TRISBbits.TRISB14 = 0;      // RB14 (SCK) as output

    // Map the SDOx and SSx outputs
    RPA0R = 0b0011;             // Set RA0 as SS output
    RPA1R = 0b0011;             // Set RA1 as SDO output

    // Turn off the SPI device before further configuration
    SPI1CONbits.ON = 0;

    // Clear the receive buffer
    (void) SPI1BUF;

    // Set the ENHBUF bit to enable the enhanced buffer mode
    SPI1CONbits.ENHBUF = 1;

    // Configure the baud rate 
    SPI1BRG = 999;              // Using Fpbclk = 20 MHz, desired SPI clock = 10 kHz

    // Clear the SPIROV (Receive Overflow) flag
    SPI1STATbits.SPIROV = 0;

    // Configure SPI1CON for 16-bit master mode
    SPI1CONbits.MSTEN = 1;      // Enable master mode
    SPI1CONbits.MODE16 = 1;     // 16-bit mode
    SPI1CONbits.MODE32 = 0;
    SPI1CONbits.FRMEN = 0;      // Disable framed SPI mode

    SPI1CONbits.MCLKSEL = 0;    // Use PBCLK as SPI clock source
    SPI1CONbits.CKP = 1;        // Clock idle state is high
    SPI1CONbits.CKE = 0;        // Data changes on idle-to-active clock transition

    SPI1CONbits.MSSEN = 1;      // Enable automatic slave select
    SPI1CONbits.FRMPOL = 0;     // Active-low frame polarity
    
    SPI1CONbits.DISSDI = 1;     // Disable SPI data input
    SPI1CONbits.SIDL = 0;       // Continue operating in Idle mode

    // Turn on the SPI device after configuration
    SPI1CONbits.ON = 1;

    uint16_t message[] = {
            0x004D, 0x0045, 0x0032, 0x0031, 0x0038, 
            0x804D, 0x8045, 0x8032, 0x8031, 0x8038
        };

    // Transmission
    while (1) {

        for (int i = 0; i < 10; i++) {
            // Wait until the transmit buffer is not full before writing
            while (SPI1STATbits.SPITBF == 1);
            SPI1BUF = message[i];
        }
        
        // Wait until the shift register is empty and the transfer buffer is empty
        while (SPI1STATbits.SRMT == 0 || SPI1STATbits.SPITBE == 0);
        for (volatile int i = 0; i < 400; i++);
    } 
}
# endif // disable Part 2 & 3 main()



