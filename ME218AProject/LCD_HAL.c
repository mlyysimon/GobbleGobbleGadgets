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
static bool LCD_BeginPixelWrite(LCD_Display_t WhichDisplay);
static bool LCD_WritePixelChunk(const uint8_t *data, uint16_t length);
static void LCD_EndPixelWrite(void);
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
            orientationData = 0x28; // landscape mode (1,1 on top left when pins are on the right side)
        } else {
            orientationData = 0x48; // portrait mode (1,1 on top left when pins are on the bottom)
        }
        LCD_SendCommandWithData(WhichDisplay, 0x36, &orientationData, 1);

        // Turn on the display
        LCD_SendCommandWithData(WhichDisplay, 0x29, NULL, 0);
    }

    return returnVal;
}

/****************************************************************************
 Function
  LCD_DrawPixel

 Description
  Draw a single pixel on the display
****************************************************************************/
bool LCD_DrawPixel(LCD_Display_t WhichDisplay, uint16_t x, uint16_t y, uint16_t color) {
    bool returnVal = true;

    if (false == isLCD_DisplayLegal(WhichDisplay)) {
        returnVal = false;
    } else {
        // Set the address window to a specific point
        if (LCD_SetAddressWindow(WhichDisplay, x, y, x, y)) {
            // Prepare for data transmission to appropriate display
            LCD_BeginPixelWrite(WhichDisplay);
            
            uint8_t pixelData[2] = {LCD_getHighByte(color), LCD_getLowByte(color)};

            LCD_WritePixelChunk(pixelData, 2);

            LCD_EndPixelWrite();
        } else {
            returnVal = false;
        }
    }

    return returnVal;
}

/****************************************************************************
 Function
  LCD_FillRectangle

 Description
  Draw a rectangle on the display
****************************************************************************/
bool LCD_FillRectangle(LCD_Display_t WhichDisplay, uint16_t xStart, uint16_t yStart, uint16_t xEnd, uint16_t yEnd, uint16_t color) {
    bool returnVal = true;

    if (false == isLCD_DisplayLegal(WhichDisplay)) {
        returnVal = false;
    } else {
        if (LCD_SetAddressWindow(WhichDisplay, xStart, yStart, xEnd, yEnd)) {
            LCD_BeginPixelWrite(WhichDisplay);
            
            // Create a buffer holding 8 pixels
            uint8_t pixelData[16];

            for (uint8_t i = 0; i < 16; i += 2) {
                pixelData[i] = LCD_getHighByte(color);
                pixelData[i + 1] = LCD_getLowByte(color);
            }

            // Calculate amount of pixels to send
            uint32_t pixelsRemaining = (uint32_t)(xEnd - xStart + 1) * (yEnd - yStart + 1);

            // Send 8 pixels at a time and keep track of how many are left
            while (pixelsRemaining >= 8) {
                LCD_WritePixelChunk(pixelData, 16);
                pixelsRemaining -= 8;
            }

            // Send any remaining pixels
            if (pixelsRemaining > 0) {
                LCD_WritePixelChunk(pixelData, pixelsRemaining * 2);
            }

            LCD_EndPixelWrite();
        } else {
            returnVal = false;
        }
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

/****************************************************************************
 Function
  LCD_BeginPixelWrite

 Description
  Prepare the LCD to receive a data stream for the LCD pixels by sending
  the RAM write command and setting DC Pin high for data mode.
****************************************************************************/
static bool LCD_BeginPixelWrite(LCD_Display_t WhichDisplay) {
    bool returnVal = true;

    if (false == isLCD_DisplayLegal(WhichDisplay)) {
        returnVal = false;
    } else {
        // Set to command mode
        *clrLATRegisters[DCPin] = mapPinMap2BitPosn[DCPin];

        // Select the requested display
        LCD_SelectDisplay(WhichDisplay);

        // Send the write pixel command
        SPIOperate_SPI1_Send8Wait(0x2C);

        // Set to data mode
        *setLATRegisters[DCPin] = mapPinMap2BitPosn[DCPin];
    }

    return returnVal;
}

/****************************************************************************
 Function
  LCD_WritePixelChunk

 Description
  Write pixels to the LCD display. Wait for transmit buffer to be empty
  every 8 transmissions.
****************************************************************************/
static bool LCD_WritePixelChunk(const uint8_t *data, uint16_t length) {
    bool returnVal = true;

    if (NULL == data && length > 0) {
        returnVal = false;
    } else {
        for (uint16_t i = 0; i < length; i++) {
            if (i % 8 == 7) {
                SPIOperate_SPI1_Send8Wait(data[i]);
            } else {
                SPIOperate_SPI1_Send8(data[i]);
            }
        }
    }

    return returnVal;
}

/****************************************************************************
 Function
  LCD_EndPixelWrite

 Description
  Check that shift register is empty, waits for transmission to complete,
  and deselects display
****************************************************************************/
static void LCD_EndPixelWrite(void) {
    while (!SPI1STATbits.SRMT || !SPI1STATbits.SPITBE);

    LCD_DeselectDisplays();
}

// Test Harness
int main(void) {
    // Configure SPI1 for the LCD
    SPISetup_BasicConfig(SPI_SPI1);
    SPISetup_SetLeader(SPI_SPI1, SPI_SMP_MID);
    SPISetup_SetBitTime(SPI_SPI1, 100); // 10 MHz
    SPISetup_MapSSOutput(SPI_SPI1, SPI_NO_PIN);
    SPISetup_MapSDOutput(SPI_SPI1, SPI_RPA1);
    SPISetup_SetClockIdleState(SPI_SPI1, SPI_CLK_LO);
    SPISetup_SetActiveEdge(SPI_SPI1, SPI_FIRST_EDGE);
    SPISetup_SetXferWidth(SPI_SPI1, SPI_8BIT);
    SPISetEnhancedBuffer(SPI_SPI1, true);
    SPISetup_EnableSPI(SPI_SPI1);

    // Configure LCD control pins
    LCD_GPIOInit(SPI_RPA0, SPI_NO_PIN, SPI_RPA2);

    // Initialize kitchen display in landscape mode
    LCD_Init(LCD_KITCHEN);

    // Fill entire screen light blue
    LCD_FillRectangle(LCD_KITCHEN, 0, 0, LONG - 1, SHORT - 1, 0xAE9D);

    // Create a red rectangle
    LCD_FillRectangle(LCD_KITCHEN, 20, 20, 120, 120, 0xF800);

    // Create a green rectangle below red
    LCD_FillRectangle(LCD_KITCHEN, 20, 150, 120, 250, 0x07E0);

    // Create a purple rectangle to the right of red
    LCD_FillRectangle(LCD_KITCHEN, 150, 20, 250, 120, 0x881F);

    // Replace purple rectangle with white rectangle
    LCD_FillRectangle(LCD_KITCHEN, 150, 20, 250, 120, 0xFFFF);

    while (1) {
    }

    return 0;

}