/****************************************************************************
 Module
     LCD_HAL.c
 Description
     LCD Hardware Abstraction Layer for ME218A project
 History
 When           Who     What/Why
 -------------- ---     --------
  11/06/26      MS      Started Coding
*****************************************************************************/

/*----------------------------- Include Files -----------------------------*/
#include <xc.h>
#include <stdbool.h>
#include <stdint.h>    // uint8_t, uint16_t, etc.
#include "bitdefs.h"   // BIT0HI, BIT1HI, etc.
#include <cp0defs.h>  // Core Timer access
#include "PIC32_SPI_HAL.h"
#include "LCD_HAL.h"
#include "FontStuff.h"

/*----------------------------- Module Defines ----------------------------*/
#define SYS_FREQ 40000000UL // Running at 40 MHz
#define ms_SCALE (SYS_FREQ / 2000UL) // Core Timer counts per millisecond
#define RESET_DELAY 5
#define SLPOUT_DELAY 5
#define LONG 480
#define SHORT 320

/*---------------------------- Module Variables ---------------------------*/
static SPI_PinMap_t Kitchen_CSPin;
static SPI_PinMap_t Fridge_CSPin;
static SPI_PinMap_t DCPin;

// these are the TRISxCLR registers indexed by the SPI_PinMap_t value
static volatile uint32_t * const clrTRISRegisters[] = { &TRISACLR, &TRISACLR,
            &TRISACLR, &TRISACLR, &TRISACLR,
            &TRISBCLR, &TRISBCLR, &TRISBCLR, &TRISBCLR, &TRISBCLR, &TRISBCLR,
            &TRISBCLR, &TRISBCLR, &TRISBCLR, &TRISBCLR, &TRISBCLR, &TRISBCLR, 
            &TRISBCLR, &TRISBCLR, &TRISBCLR, &TRISBCLR
};

// these are the ANSELxCLR registers indexed by the SPI_PinMap_t value
static volatile uint32_t * const clrANSELRegisters[] = { &ANSELACLR, &ANSELACLR,
         &ANSELACLR, &ANSELACLR, &ANSELACLR,
         &ANSELBCLR, &ANSELBCLR, &ANSELBCLR, &ANSELBCLR, &ANSELBCLR, &ANSELBCLR,
         &ANSELBCLR, &ANSELBCLR, &ANSELBCLR, &ANSELBCLR, &ANSELBCLR, &ANSELBCLR, 
         &ANSELBCLR, &ANSELBCLR, &ANSELBCLR, &ANSELBCLR
};

// these are the LATxSET registers indexed by the SPI_PinMap_t value
static volatile uint32_t * const setLATRegisters[] = { &LATASET, &LATASET,
         &LATASET, &LATASET, &LATASET,
         &LATBSET, &LATBSET, &LATBSET, &LATBSET, &LATBSET, &LATBSET,
         &LATBSET, &LATBSET, &LATBSET, &LATBSET, &LATBSET, &LATBSET, 
         &LATBSET, &LATBSET, &LATBSET, &LATBSET
};

// these are the LATxCLR registers indexed by the SPI_PinMap_t value
static volatile uint32_t * const clrLATRegisters[] = { &LATACLR, &LATACLR,
         &LATACLR, &LATACLR, &LATACLR,
         &LATBCLR, &LATBCLR, &LATBCLR, &LATBCLR, &LATBCLR, &LATBCLR,
         &LATBCLR, &LATBCLR, &LATBCLR, &LATBCLR, &LATBCLR, &LATBCLR, 
         &LATBCLR, &LATBCLR, &LATBCLR, &LATBCLR
};

// these are the bit positions indexed by the SPI_PinMap_t value
static uint32_t const mapPinMap2BitPosn[] = { 1<<0, 1<<1,
         1<<2, 1<<3, 1<<4,
         1<<0, 1<<1, 1<<2, 1<<3, 1<<4, 1<<5,
         1<<6, 1<<7, 1<<8, 1<<9, 1<<10, 1<<11, 
         1<<12, 1<<13, 1<<14, 1<<15
};

/*---------------------------- Module Functions ---------------------------*/
static bool isLCD_DisplayLegal(LCD_Display_t WhichDisplay);
static bool LCD_SelectDisplay(LCD_Display_t WhichDisplay);
static void LCD_DeselectDisplays(void);
static bool LCD_SendCommandWithData(LCD_Display_t WhichDisplay, uint8_t cmd, const uint8_t *data, uint16_t length);
static void LCD_DelayMs(uint16_t milliseconds);
static bool LCD_SetAddressWindow(LCD_Display_t WhichDisplay, uint16_t xStart, uint16_t yStart, uint16_t xEnd, uint16_t yEnd);
static void LCD_getDimensions(LCD_Display_t WhichDisplay, uint16_t * width, uint16_t * height);
static uint8_t LCD_getHighByte(uint16_t value);
static uint8_t LCD_getLowByte(uint16_t value);
int main(void);

/****************************************************************************
 Function
  LCD_GPIOInit

 Description
  Initializes each CS pin used for both the LCD displays and their shared D/C. 
  This function should be called once at the beginning of the program.
****************************************************************************/
void LCD_GPIOInit(SPI_PinMap_t Which_KCSPin, SPI_PinMap_t Which_FCSPin, SPI_PinMap_t Which_DCPin) {
    Kitchen_CSPin = Which_KCSPin;
    Fridge_CSPin = Which_FCSPin;
    DCPin = Which_DCPin;

    *clrANSELRegisters[Kitchen_CSPin] = mapPinMap2BitPosn[Kitchen_CSPin]; // Disable analog on Kitchen CS pin
    *clrANSELRegisters[Fridge_CSPin] = mapPinMap2BitPosn[Fridge_CSPin]; // Disable analog on Fridge CS pin
    *clrANSELRegisters[DCPin] = mapPinMap2BitPosn[DCPin]; // Disable analog on DC pin

    *setLATRegisters[Kitchen_CSPin] = mapPinMap2BitPosn[Kitchen_CSPin]; // Set Kitchen CS pin high (inactive)
    *setLATRegisters[Fridge_CSPin] = mapPinMap2BitPosn[Fridge_CSPin]; // Set Fridge CS pin high (inactive)
    *clrLATRegisters[DCPin] = mapPinMap2BitPosn[DCPin]; // Set DC pin low (command mode)

    *clrTRISRegisters[Kitchen_CSPin] = mapPinMap2BitPosn[Kitchen_CSPin];  // Set Kitchen CS pin as output
    *clrTRISRegisters[Fridge_CSPin] = mapPinMap2BitPosn[Fridge_CSPin];  // Set Fridge CS pin as output
    *clrTRISRegisters[DCPin] = mapPinMap2BitPosn[DCPin];  // Set DC pin as output
}

/****************************************************************************
 Function
  LCD_Init

 Description
  Initializes the LCD for the specified display (kitchen or fridge). This 
  function should be called once at the beginning of the program after 
  LCD_GPIOInit. Kitchen display is set into landscape mode, while fridge 
  display is set into portrait mode.
****************************************************************************/
bool LCD_Init(LCD_Display_t WhichDisplay) {
    bool returnVal = true;

    if (false == isLCD_DisplayLegal(WhichDisplay)) {
        returnVal = false;
    } else {

        // Software reset
        LCD_SendCommandWithData(WhichDisplay, 0x01, NULL, 0);
        LCD_DelayMs(RESET_DELAY);

        // Exit sleep mode
        LCD_SendCommandWithData(WhichDisplay, 0x11, NULL, 0);
        LCD_DelayMs(SLPOUT_DELAY);

        // Set pixel format to 16 bits per pixel
        uint8_t pixelFormatData = 0x55;
        LCD_SendCommandWithData(WhichDisplay, 0x3A, &pixelFormatData, 1);
        
        // set the orientation of the display
        uint8_t orientationData;
        if (LCD_KITCHEN == WhichDisplay) {
            orientationData = 0x20; // landscape mode
        } else {
            orientationData = 0x00; // portrait mode
        }
        LCD_SendCommandWithData(WhichDisplay, 0x36, &orientationData, 1);

        // Turn on the display
        LCD_SendCommandWithData(WhichDisplay, 0x29, NULL, 0);
    }

    return returnVal;
}

/**************************** Private Helpers ******************************/

/****************************************************************************
 Function
    isLCD_DisplayLegal

 Description
   Compares the requested display to the legal displays.
   
****************************************************************************/

static bool isLCD_DisplayLegal(LCD_Display_t WhichDisplay) {
    return (WhichDisplay == LCD_KITCHEN || WhichDisplay == LCD_FRIDGE);
}

/****************************************************************************
 Function
  LCD_SelectDisplay

 Description
  Selects which display to communicate with by asserting the appropriate 
  CS line and de-asserting the other.
****************************************************************************/
static bool LCD_SelectDisplay(LCD_Display_t WhichDisplay) {
    bool returnVal = true;
    
    if (false == isLCD_DisplayLegal(WhichDisplay)) {
        returnVal = false;
    } else {
        if (LCD_KITCHEN == WhichDisplay) {
            *setLATRegisters[Fridge_CSPin] = mapPinMap2BitPosn[Fridge_CSPin]; // de-assert Fridge CS
            *clrLATRegisters[Kitchen_CSPin] = mapPinMap2BitPosn[Kitchen_CSPin]; // assert Kitchen CS
        } else {
            *setLATRegisters[Kitchen_CSPin] = mapPinMap2BitPosn[Kitchen_CSPin]; // de-assert Kitchen CS
            *clrLATRegisters[Fridge_CSPin] = mapPinMap2BitPosn[Fridge_CSPin]; // assert Fridge CS
        }
    }

    return returnVal;
}

/****************************************************************************
 Function
  LCD_DeselectDisplays

 Description
  Deassert both CS lines
****************************************************************************/
static void LCD_DeselectDisplays(void) {
    *setLATRegisters[Kitchen_CSPin] = mapPinMap2BitPosn[Kitchen_CSPin]; // deassert Kitchen CS
    *setLATRegisters[Fridge_CSPin] = mapPinMap2BitPosn[Fridge_CSPin]; // deassert Fridge CS
}

/****************************************************************************
 Function
  LCD_SendCommandWithData

 Description
  Send data to the specified display after sending a command. This function 
  will assert the appropriate CS line, set the DC line low for command mode, 
  send the command over SPI, then set the DC line high for data mode and 
  send the data over SPI.
****************************************************************************/
static bool LCD_SendCommandWithData(LCD_Display_t WhichDisplay, uint8_t cmd, const uint8_t *data, uint16_t length) {
    bool returnVal = true;

    if (false == isLCD_DisplayLegal(WhichDisplay) || (data == NULL && length > 0)) {
        returnVal = false;
    } else {
        // Set DC pin low for command mode
        *clrLATRegisters[DCPin] = mapPinMap2BitPosn[DCPin];

        // Select the display
        LCD_SelectDisplay(WhichDisplay);

        // Send the command over SPI and wait for transmission to complete
        SPIOperate_SPI1_Send8Wait(cmd);

        // Set DC pin high for data mode
        *setLATRegisters[DCPin] = mapPinMap2BitPosn[DCPin];

        // Send the data over SPI and wait for transmission to complete
        for (uint16_t i = 0; i < length; i++) {
            SPIOperate_SPI1_Send8Wait(data[i]);
        }

        // Deselect both displays
        LCD_DeselectDisplays();
    }

    return returnVal;
}

/****************************************************************************
 Function
  LCD_DelayMs

 Description
  Delays for the specified number of milliseconds.
****************************************************************************/
static void LCD_DelayMs(uint16_t milliseconds) {
    uint32_t startTime = _CP0_GET_COUNT();
    uint32_t delayCounts = milliseconds * ms_SCALE;

    while ((_CP0_GET_COUNT() - startTime) < delayCounts);
}

/****************************************************************************
 Function
  LCD_getDimensions

 Description
  Returns the width and height of the specified display in pixels.
****************************************************************************/
static void LCD_getDimensions(LCD_Display_t WhichDisplay, uint16_t * width, uint16_t * height) {
    if (LCD_KITCHEN == WhichDisplay) {
        *width = LONG;
        *height = SHORT;
    } else {
        *width = SHORT;
        *height = LONG;
    }
}

/****************************************************************************
 Function
  LCD_getHighByte

 Description
  Returns the high byte of a 16 bit number
 ****************************************************************************/
static uint8_t LCD_getHighByte(uint16_t value) {
    return (value >> 8) & 0xFF;
}

/****************************************************************************
 Function
  LCD_getLowByte

 Description
  Returns the low byte of a 16 bit number
 ****************************************************************************/
static uint8_t LCD_getLowByte(uint16_t value) {
    return value & 0xFF;
}

/****************************************************************************
 Function
  LCD_SetAddressWindow

 Description
    Sets the address window for the specified display. This function defines the 
    rectangular area of the display where pixel data will be written. The 
    parameters xStart, yStart, xEnd, and yEnd define the top-left and bottom-right 
    corners of the rectangle.
 ****************************************************************************/
static bool LCD_SetAddressWindow(LCD_Display_t WhichDisplay, uint16_t xStart, uint16_t yStart, uint16_t xEnd, uint16_t yEnd) {
    bool returnVal = true;

    if (false == isLCD_DisplayLegal(WhichDisplay)) {
        returnVal = false;
    } else {
        uint16_t width;
        uint16_t height;

        LCD_getDimensions(WhichDisplay, &width, &height);

        if (xStart > xEnd || xEnd >= width ||  yStart > yEnd ||  yEnd >= height) {
            returnVal = false;
        } else {

            // Set column address
            uint8_t colData[4] = {LCD_getHighByte(xStart), LCD_getLowByte(xStart), LCD_getHighByte(xEnd), LCD_getLowByte(xEnd)};
            LCD_SendCommandWithData(WhichDisplay, 0x2A, colData, 4);

            // Set row address
            uint8_t rowData[4] = {LCD_getHighByte(yStart), LCD_getLowByte(yStart), LCD_getHighByte(yEnd), LCD_getLowByte(yEnd)};
            LCD_SendCommandWithData(WhichDisplay, 0x2B, rowData, 4);
        }
    }
    return returnVal;
}

// Test Harness

int main(void) {
    while(1);
}