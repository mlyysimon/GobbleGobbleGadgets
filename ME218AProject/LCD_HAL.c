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

/*----------------------------- Include Files -----------------------------*/
#include <xc.h>
#include <stdbool.h>
#include <stdint.h>    // uint8_t, uint16_t, etc.
#include "bitdefs.h"   // BIT0HI, BIT1HI, etc.
#include <cp0defs.h>  // Core Timer access
#include "PIC32_SPI_HAL.h"
#include "LCD_HAL.h"
#include "FontStuff.h"
#include "BITMAP.h"
#include "Button_HAL.h"
#include "Joystick_HAL.h"

/*----------------------------- Module Defines ----------------------------*/
#define SYS_FREQ 40000000UL // Running at 40 MHz
#define ms_SCALE (SYS_FREQ / 2000UL) // Core Timer counts per millisecond
#define RESET_DELAY 100
#define SLPOUT_DELAY 100
#define LONG 480
#define SHORT 320

#define TILE_SIZE 120
#define TILE_GAP 20

#define GRID_START_X 30
#define GRID_START_Y 40

#define KITCHEN_BG_COLOR 0xF52B
#define LCD_TRANSPARENT_COLOR 0xF81F
#define SPEECH_BG_COLOR 0xf652
#define SPEECH_OUTLINE 0x48c1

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
static bool LCD_DrawTextLine(LCD_Display_t WhichDisplay, uint16_t xStart, uint16_t y, uint16_t areaWidth, const char * text, uint32_t length, 
                                uint16_t textColor, uint16_t backgroundColor, uint8_t scale, LCD_Alignment_t alignment);
static bool Kitchen_DrawBubbleTailHelper(uint16_t x, uint16_t y, uint16_t tailWidth, uint16_t tailHeight, uint16_t color);
static bool Kitchen_DrawBubbleTail(uint16_t x, uint16_t y, uint16_t tailWidth, uint16_t tailHeight, uint16_t fillColor, uint16_t borderColor, 
                                uint8_t thickness);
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
    return LCD_FillRectangle(WhichDisplay, x, y, x, y, color);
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
            
            uint8_t pixelData[2] = {LCD_getHighByte(color), LCD_getLowByte(color)};

            // Calculate amount of pixels to send
            uint32_t pixelsRemaining = (uint32_t)(xEnd - xStart + 1) * (yEnd - yStart + 1);

            while (pixelsRemaining > 0) {
                LCD_WritePixelChunk(pixelData, 2);
                pixelsRemaining --;
            }

            LCD_EndPixelWrite();
        } else {
            returnVal = false;
        }
    }

    return returnVal;
}

/****************************************************************************
 Function
  LCD_FillScreen

 Description
  Fill the entire screen one color
****************************************************************************/
bool LCD_FillScreen(LCD_Display_t WhichDisplay, uint16_t color) {
    if (false == isLCD_DisplayLegal(WhichDisplay)) {
        return false;
    }

    uint16_t width;
    uint16_t height;

    // get dimensions for display
    LCD_getDimensions(WhichDisplay, &width, &height);

    // fill display
    return LCD_FillRectangle(WhichDisplay, 0, 0, width - 1, height - 1, color);
}

/****************************************************************************
 Function
  LCD_DrawChar

 Description
  Draw a single character using FontStuff
****************************************************************************/
bool LCD_DrawChar(LCD_Display_t WhichDisplay, uint16_t x, uint16_t y, char character, uint16_t textColor, uint16_t backgroundColor, uint8_t scale) {
    bool returnVal = true;

    if (false == isLCD_DisplayLegal(WhichDisplay) || (unsigned char)character < 32 || (unsigned char)character > 127 || scale == 0) {
        returnVal = false;
    } else {

        uint32_t xEnd = x + (4 * scale) - 1;
        uint32_t yEnd = y + (6 * scale) - 1;

        if (xEnd > UINT16_MAX || yEnd > UINT16_MAX) {
            returnVal = false;
        } else if (LCD_SetAddressWindow(WhichDisplay, x, y, xEnd, yEnd)) {
            LCD_BeginPixelWrite(WhichDisplay);

            uint8_t textData[2] = {LCD_getHighByte(textColor), LCD_getLowByte(textColor)};
            uint8_t backgroundData[2] = {LCD_getHighByte(backgroundColor), LCD_getLowByte(backgroundColor)};
        
            for (uint8_t row = 0; row < 6; row++) {
                uint8_t rowBits = getFontLine(character, row);

                // Repeat each font row vertically
                for (uint8_t rowScale = 0; rowScale < scale; rowScale++) {

                    for (uint8_t col = 0; col < 4; col++) {
                        const uint8_t * pixelData;

                        if (rowBits & (1 << (3 - col))) {
                            pixelData = textData;
                        } else {
                            pixelData = backgroundData;
                        }

                        // Repeat each font pixel horizontally
                        for (uint8_t colScale = 0; colScale < scale; colScale++) {
                            LCD_WritePixelChunk(pixelData, 2);
                        }
                    }
                }
            }

            LCD_EndPixelWrite();
        } else {
            returnVal = false;
        }
    }

    return returnVal;
}

/****************************************************************************
 Function
  LCD_DrawString

 Description
  Draw a string of characters using FontStuff
****************************************************************************/
bool LCD_DrawString(LCD_Display_t WhichDisplay, uint16_t x, uint16_t y, const char *text, uint16_t textColor, uint16_t backgroundColor, uint8_t scale) {
    bool returnVal = true;

    if (false == isLCD_DisplayLegal(WhichDisplay) || text == NULL || scale == 0) {
        returnVal = false;
    } else {
        int32_t currentX = x;

        for (uint32_t character = 0; text[character] != '\0'; character++) {
            if (LCD_DrawChar(WhichDisplay, currentX, y, text[character], textColor, backgroundColor, scale)) {
                currentX += 4 * scale;
            } else {
                returnVal = false;
                break;
            }
        }
    }

    return returnVal;
}

/****************************************************************************
 Function
  LCD_DrawText

 Description
  Draw a string of characters with alignment and wrapping
****************************************************************************/

bool LCD_DrawText(LCD_Display_t WhichDisplay, uint16_t xStart, uint16_t yStart, uint16_t xEnd, uint16_t yEnd, const char *text, uint16_t textColor, 
                    uint16_t backgroundColor, uint8_t scale, LCD_Alignment_t alignment) {
    bool returnVal = true;

    if (false == isLCD_DisplayLegal(WhichDisplay) || text == NULL || scale == 0 || (alignment != LCD_ALIGN_LEFT &&
        alignment != LCD_ALIGN_CENTER && alignment != LCD_ALIGN_RIGHT)) {
        returnVal = false;
    } else {
        uint16_t displayWidth;
        uint16_t displayHeight;
        LCD_getDimensions(WhichDisplay, &displayWidth, &displayHeight);

        // Validate text area coordinates
        if (xStart > xEnd || yStart > yEnd || xEnd >= displayWidth || yEnd >= displayHeight) {
            returnVal = false;
        } else {
            uint32_t areaWidth = (uint32_t)xEnd - xStart + 1;
            uint32_t areaHeight = (uint32_t)yEnd - yStart + 1;

            uint32_t charWidth = 4 * scale;
            uint32_t charHeight = 6 * scale;

            uint32_t maxCharsPerLine = areaWidth / charWidth;
            uint32_t maxLines = areaHeight / charHeight;

            uint32_t textIndex = 0;
            uint32_t currentY = yStart;

            if (maxCharsPerLine == 0 || maxLines == 0) {
                returnVal = false;
            } else {
                for (uint32_t line = 0;
                     line < maxLines && text[textIndex] != '\0'; line++) {

                    if (text[textIndex] == '\0') {
                        break;
                    }

                    uint32_t lineLength = 0;
                    bool wrappedAtSpace = false;

                    // Count characters that fit on this line
                    while (lineLength < maxCharsPerLine && text[textIndex + lineLength] != '\0' && text[textIndex + lineLength] != '\n') {
                        lineLength++;
                    }

                    // Wrap at the last space if a word is cut off
                    if (lineLength == maxCharsPerLine && text[textIndex + lineLength] != '\0' && text[textIndex + lineLength] != '\n' && 
                        text[textIndex + lineLength] != ' ' && text[textIndex + lineLength - 1] != ' ') {

                        uint32_t searchLength = lineLength;

                        while (searchLength > 0 && text[textIndex + searchLength - 1] != ' ') {
                            searchLength--;
                        }

                        if (searchLength > 1 && text[textIndex + searchLength - 2] != ' ') {
                            lineLength = searchLength - 1;
                            wrappedAtSpace = true;
                        }
                    }

                    // Handle a separator space immediately after a full line
                    if (lineLength == maxCharsPerLine &&
                        text[textIndex + lineLength] == ' ' &&
                        text[textIndex + lineLength + 1] != '\0') {
                        wrappedAtSpace = true;
                    }

                    // Draw this line with the requested alignment
                    if (!LCD_DrawTextLine(WhichDisplay, xStart, (uint16_t)currentY, (uint16_t)areaWidth, text + textIndex, lineLength, textColor, 
                        backgroundColor, scale, alignment)) {
                        returnVal = false;
                        break;
                    }

                    // Advance to the next portion of the string
                    textIndex += lineLength;

                    // Skip only the separator space used for wrapping
                    if (wrappedAtSpace) {
                        textIndex++;
                    }

                    // Handle explicit newline
                    if (text[textIndex] == '\n') {
                        textIndex++;
                    }

                    currentY += charHeight;
                }

                // Check whether the entire string was displayed
                if (text[textIndex] != '\0') {
                    returnVal = false;
                }
            }
        }
    }

    return returnVal;
}

/****************************************************************************
 Function
  LCD_DrawBitmap

 Description
  Draw each pixel in a bitmap
****************************************************************************/
bool LCD_DrawBitmap(LCD_Display_t WhichDisplay, uint16_t x, uint16_t y, const LCD_Bitmap_t *bitmap, uint16_t backgroundColor) {
    bool returnVal = true;

    if (false == isLCD_DisplayLegal(WhichDisplay) || bitmap == NULL) {
        returnVal = false;
    } else {
        uint32_t xEnd = (uint32_t)x + bitmap->width - 1;
        uint32_t yEnd = (uint32_t)y + bitmap->height - 1;

        if (!LCD_SetAddressWindow(WhichDisplay, x, y, xEnd, yEnd)) {
            returnVal = false;
        } else {
            LCD_BeginPixelWrite(WhichDisplay);

            for (uint16_t run = 0; run < bitmap->runCount; run++) {
                uint16_t count = bitmap->runs[2 * run];
                uint16_t color = bitmap->runs[2 * run + 1];

                if (color == LCD_TRANSPARENT_COLOR) {
                    color = backgroundColor;
                }

                uint8_t pixelData[2] = {
                    LCD_getHighByte(color),
                    LCD_getLowByte(color)
                };

                for (uint16_t i = 0; i < count; i++) {
                    LCD_WritePixelChunk(pixelData, 2);
                }
            }

            LCD_EndPixelWrite();
        }
    }

    return returnVal;
}

/****************************************************************************
 Function
  LCD_DrawOutlineRectangle

 Description
  Draw a rectangular outline of variable thickness and color
****************************************************************************/
bool LCD_DrawOutlineRectangle(LCD_Display_t WhichDisplay, uint16_t xStart, uint16_t yStart, uint16_t xEnd, uint16_t yEnd,
    uint16_t color, uint8_t thickness) {
    bool returnVal = true;

    // draw top line
    if (!LCD_FillRectangle(WhichDisplay, xStart, yStart, xEnd, yStart + thickness - 1, color)) {
        returnVal = false;
    }

    // draw right line
    if (!LCD_FillRectangle(WhichDisplay, xEnd - thickness + 1, yStart, xEnd, yEnd, color)) {
        returnVal = false;
    }

    // draw bottom line
    if (!LCD_FillRectangle(WhichDisplay, xStart, yEnd - thickness + 1, xEnd, yEnd, color)) {
        returnVal = false;
    }

    // draw left line
    if (!LCD_FillRectangle(WhichDisplay, xStart, yStart, xStart + thickness - 1, yEnd, color)) {
        returnVal = false;
    }

    return returnVal;
}

void KitchenDisplay_Init() {
    // Fill the entire screen
    LCD_FillScreen(LCD_KITCHEN, KITCHEN_BG_COLOR);

    // Draw the speech bubble
    LCD_FillRectangle(LCD_KITCHEN, 25, 25, 455, 175, SPEECH_BG_COLOR);
    LCD_DrawOutlineRectangle(LCD_KITCHEN, 20, 20, 460, 180, SPEECH_OUTLINE, 5);
    Kitchen_DrawBubbleTail(100, 175, 40, 30, SPEECH_BG_COLOR, SPEECH_OUTLINE, 5);
    LCD_DrawText(LCD_KITCHEN, 40, 40, 440, 160, "Hello there, young chef. My name is Chef Gobbles, welcome to my kitchen!", 0x0000, SPEECH_BG_COLOR, 4, LCD_ALIGN_LEFT);

    // Draw the turkey
    LCD_DrawBitmap(LCD_KITCHEN, 30, 210, Bitmap_Get(BITMAP_CHEF_GOBBLES), KITCHEN_BG_COLOR);

    // Create nameplate
    LCD_FillRectangle(LCD_KITCHEN, 120, 240, 250, 280, SPEECH_OUTLINE);
    LCD_DrawText(LCD_KITCHEN, 125, 250, 245, 275, "Master Chef\nGobble Gobbles", SPEECH_BG_COLOR, SPEECH_OUTLINE, 2, LCD_ALIGN_CENTER);

    // Phase Tracker
    LCD_DrawText(LCD_KITCHEN, 300, 250, 455, 275, "Phase 1/7", SPEECH_OUTLINE, KITCHEN_BG_COLOR, 3, LCD_ALIGN_RIGHT);
}

void KitchenDisplay_ShowMessage(const char *message) {

    // clear out speech bubble
    LCD_FillRectangle(LCD_KITCHEN, 25, 25, 455, 175, SPEECH_BG_COLOR);
    
    // Display text
    LCD_DrawText(LCD_KITCHEN, 40, 40, 440, 160, message, 0x0000, SPEECH_BG_COLOR, 4, LCD_ALIGN_LEFT);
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
    if (NULL == data && length > 0) {
        return false;
    }

    for (uint16_t i = 0; i < length; i++) {
        // Wait until the SPI transmit FIFO has room
        while (SPI1STATbits.SPITBF);

        // Queue the next byte for transmission
        SPIOperate_SPI1_Send8(data[i]);

        // if there's data in receive buffer, clear
        while (!SPI1STATbits.SPIRBE) {
            (void) SPI1BUF;
        }
    }

    return true;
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

    // Discard any remaining received data
    while (!SPI1STATbits.SPIRBE) {
        (void) SPI1BUF;
    }

    LCD_DeselectDisplays();
}

/****************************************************************************
 Function
  LCD_DrawTextLine

 Description
  Helper to draw text in correct alignment
****************************************************************************/
static bool LCD_DrawTextLine(LCD_Display_t WhichDisplay, uint16_t xStart, uint16_t y, uint16_t areaWidth, const char * text, uint32_t length, 
                                uint16_t textColor, uint16_t backgroundColor, uint8_t scale, LCD_Alignment_t alignment) {
    
    bool returnVal = true;
    
    if (false == isLCD_DisplayLegal(WhichDisplay) || text == NULL || scale == 0) {
        returnVal = false;
    } else {
        //Calculate lineWidth = character count * 4 (width of each character) * scale
        uint32_t lineWidth = length * 4 * scale;
        uint32_t currentX;

        if (lineWidth <= areaWidth) {
            // Set starting position based onf alignment
            if (LCD_ALIGN_LEFT == alignment) {
                currentX = xStart;
            } else if (LCD_ALIGN_CENTER == alignment) {
                currentX = xStart + (areaWidth - lineWidth) / 2;
            } else {
                currentX = xStart + areaWidth - lineWidth;
            }

            for (uint32_t i = 0; i < length; i++) {
                if (!LCD_DrawChar(WhichDisplay, currentX, y, text[i], textColor, backgroundColor, scale)) {
                    returnVal = false;
                    break;
                }

                currentX += 4 * scale;
            }
        } else {
            returnVal = false;
        }
    }

    return returnVal;
}

/****************************************************************************
 Function
  Kitchen_DrawBubbleTail

 Description
  Helper to draw the tail of the speech bubble
****************************************************************************/
static bool Kitchen_DrawBubbleTailHelper(uint16_t x, uint16_t y, uint16_t tailWidth, uint16_t tailHeight, uint16_t color) {
    bool returnVal = true;

    for (uint16_t row = 0; row < tailHeight; row++) {
        uint16_t rowWidth = tailWidth - ((uint32_t)row * tailWidth / tailHeight);

        if (!LCD_FillRectangle(LCD_KITCHEN, x, y + row, x + rowWidth - 1, y + row, color)) {
            returnVal = false;
        }
    }

    return returnVal;
}

/****************************************************************************
 Function
  Kitchen_DrawBubbleTail

 Description
  Actually draw the tail of the speech bubble
****************************************************************************/
static bool Kitchen_DrawBubbleTail(uint16_t x, uint16_t y, uint16_t tailWidth, uint16_t tailHeight, uint16_t fillColor, uint16_t borderColor, uint8_t thickness) {
    bool returnVal = true;

    Kitchen_DrawBubbleTailHelper(x - thickness + 1, y, tailWidth + thickness * 2, tailHeight + thickness * 2, borderColor);
    Kitchen_DrawBubbleTailHelper(x, y, tailWidth, tailHeight, fillColor);

    return returnVal;
}

// Test Harness
int main(void) {
    // Configure SPI1 for the LCD
    SPISetup_BasicConfig(SPI_SPI1);
    SPISetup_SetLeader(SPI_SPI1, SPI_SMP_MID);
    SPISetup_SetBitTime(SPI_SPI1, 100); // 10 MHz
    SPISetup_MapSSOutput(SPI_SPI1, SPI_NO_PIN);
    SPISetup_MapSDOutput(SPI_SPI1, SPI_RPB8);
    SPISetup_SetClockIdleState(SPI_SPI1, SPI_CLK_LO);
    SPISetup_SetActiveEdge(SPI_SPI1, SPI_FIRST_EDGE);
    SPISetup_SetXferWidth(SPI_SPI1, SPI_8BIT);
    SPISetEnhancedBuffer(SPI_SPI1, true);
    SPISetup_EnableSPI(SPI_SPI1);

    // Configure LCD control pins
    LCD_GPIOInit(SPI_RPB9, SPI_NO_PIN, SPI_RPB13);

    LCD_Init(LCD_KITCHEN);
    KitchenDisplay_Init();

    Button_Init();
    Joystick_ADCInit();

    while (1) {
        if (Button_IsPressed(BUTTON_ACTION)) {
            KitchenDisplay_ShowMessage("Starting Demo!");
            LCD_DelayMs(1000);

            // Remember the previous input state
            int previousState = -1;

            while (1) {
                uint16_t x = Joystick_ReadX();
                uint16_t y = Joystick_ReadY();

                int currentState = 0;

                if (Button_IsPressed(BUTTON_ACTION)) {
                    currentState = 1;
                } else if (x < 300) {
                    currentState = 2;
                } else if (x > 600) {
                    currentState = 3;
                } else if (y < 300) {
                    currentState = 4;
                } else if (y > 600) {
                    currentState = 5;
                }

                // Only update the display when something changes
                if (currentState != previousState) {
                    switch (currentState) {
                        case 0:
                            KitchenDisplay_ShowMessage("Waiting for input...");
                            break;

                        case 1:
                            KitchenDisplay_ShowMessage("Button was pressed!");
                            break;

                        case 2:
                            KitchenDisplay_ShowMessage("Joystick left!");
                            break;

                        case 3:
                            KitchenDisplay_ShowMessage("Joystick right!");
                            break;

                        case 4:
                            KitchenDisplay_ShowMessage("Joystick up!");
                            break;

                        case 5:
                            KitchenDisplay_ShowMessage("Joystick down!");
                            break;
                    }

                    previousState = currentState;
                }
            }
        }
    }
}