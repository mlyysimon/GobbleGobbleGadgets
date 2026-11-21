/****************************************************************************
 Module
   LCD_HAL.c

 Description
   Hardware abstraction layer for the two ST7796S SPI LCD displays

   Manages display initialization, chip-select and data/command
   control, SPI communication, and display orientation.

   Provides drawing functions for pixels, rectangles, circles,
   text, and run-length encoded RGB565 bitmaps.

   Supports a landscape kitchen display and a portrait fridge
   display sharing the same SPI1 module.

 History
   When           Who     What/Why
   -------------- ---     --------
   11/06/26       MS      Started Coding
   11/20/26       MS      Refactoring
****************************************************************************/

/*----------------------------- Include Files -----------------------------*/

// This module
#include "LCD_HAL.h"

// Standard Libraries
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>         // NULL

// PIC32 Hardware
#include <xc.h>
#include <cp0defs.h>        // Core Timer access
#include "PIC32_SPI_HAL.h"

// Font Library
#include "FontStuff.h"

/*----------------------------- Module Defines ----------------------------*/

// System clock and Core Timer timing
#define SYS_FREQ                 40000000UL
#define MS_SCALE                 (SYS_FREQ / 2000UL)

// LCD initialization delays (milliseconds)
#define LCD_RESET_DELAY          150u
#define LCD_SLPOUT_DELAY         150u

// Display dimensions (pixels)
#define LCD_LONG_SIDE            480u
#define LCD_SHORT_SIDE           320u

// RGB565 color treated as transparent in bitmap assets
#define LCD_TRANSPARENT_COLOR    0xF81Fu

/*---------------------------- Module Variables ---------------------------*/
static SPI_PinMap_t Kitchen_CSPin;
static SPI_PinMap_t Fridge_CSPin;
static SPI_PinMap_t DCPin;
static LCD_Display_t lastActive = -1;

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

/*----------------------- Private Function Prototypes ----------------------*/
static bool isLCD_DisplayLegal(LCD_Display_t WhichDisplay);
static bool LCD_SelectDisplay(LCD_Display_t WhichDisplay);
static void LCD_DeselectDisplays(void);
static bool LCD_SendCommandWithData(LCD_Display_t WhichDisplay, uint8_t cmd, const uint8_t *data, uint16_t length);
static void LCD_DelayMs(uint16_t milliseconds);
static bool LCD_SetAddressWindow(LCD_Display_t WhichDisplay, uint16_t xStart, uint16_t yStart, uint16_t xEnd, uint16_t yEnd);
static void LCD_getDimensions(LCD_Display_t WhichDisplay, uint16_t *width, uint16_t *height);
static uint8_t LCD_getHighByte(uint16_t value);
static uint8_t LCD_getLowByte(uint16_t value);
static bool LCD_BeginPixelWrite(LCD_Display_t WhichDisplay);
static bool LCD_WritePixelChunk(const uint8_t *data, uint16_t length);
static void LCD_EndPixelWrite(void);
static bool LCD_DrawTextLine(LCD_Display_t WhichDisplay, uint16_t xStart, uint16_t y, uint16_t areaWidth, const char * text, uint32_t length, uint16_t textColor, uint16_t backgroundColor, uint8_t scale, LCD_Alignment_t alignment);
static void LCD_GetGlyphBounds(unsigned char character, uint8_t *left, uint8_t *width);
static uint32_t LCD_GetCharAdvance(unsigned char character, uint8_t scale);

/****************************************************************************
 Function
   LCD_GPIOInit

 Parameters
   Which_KCSPin: GPIO pin assigned to the kitchen display CS
   Which_FCSPin: GPIO pin assigned to the fridge display CS
   Which_DCPin: Shared GPIO pin assigned to data/command control

 Description
   Initializes the GPIO control pins for both LCD displays.

   Disables analog functionality on the selected pins,
   sets both chip-select lines inactive, and configures
   the shared data/command line for command mode.

   Configures all three control pins as digital outputs.

 Notes
   Must be called once after basic PIC32 hardware setup
   and before sending commands to either LCD.
****************************************************************************/
void LCD_GPIOInit(SPI_PinMap_t Which_KCSPin, SPI_PinMap_t Which_FCSPin, SPI_PinMap_t Which_DCPin) {
    Kitchen_CSPin = Which_KCSPin;
    Fridge_CSPin = Which_FCSPin;
    DCPin = Which_DCPin;

    // Disable analog on all pins
    *clrANSELRegisters[Kitchen_CSPin] = mapPinMap2BitPosn[Kitchen_CSPin];
    *clrANSELRegisters[Fridge_CSPin] = mapPinMap2BitPosn[Fridge_CSPin];
    *clrANSELRegisters[DCPin] = mapPinMap2BitPosn[DCPin];

    // Set chip select pins high and data/command pin low (command mode)
    *setLATRegisters[Kitchen_CSPin] = mapPinMap2BitPosn[Kitchen_CSPin];
    *setLATRegisters[Fridge_CSPin] = mapPinMap2BitPosn[Fridge_CSPin];
    *clrLATRegisters[DCPin] = mapPinMap2BitPosn[DCPin];

    // Set all pins as outputs
    *clrTRISRegisters[Kitchen_CSPin] = mapPinMap2BitPosn[Kitchen_CSPin];
    *clrTRISRegisters[Fridge_CSPin] = mapPinMap2BitPosn[Fridge_CSPin];
    *clrTRISRegisters[DCPin] = mapPinMap2BitPosn[DCPin];
}

/****************************************************************************
 Function
   LCD_SoftwareReset

 Description
   Performs a software reset of both LCD displays.

   Sends the LCD's software reset command to the kitchen
   and fridge displays, then waits for reset completion.

 Notes
   Requires LCD GPIO and SPI initialization to be complete.
****************************************************************************/
void LCD_SoftwareReset(void) {
    LCD_SendCommandWithData(LCD_KITCHEN, 0x01, NULL, 0);
    LCD_SendCommandWithData(LCD_FRIDGE, 0x01, NULL, 0);
    LCD_DelayMs(LCD_RESET_DELAY);
}

/****************************************************************************
 Function
   LCD_Init

 Parameters
   WhichDisplay: Kitchen or fridge display to initialize

 Returns
   bool: True if the display identifier is valid,
         false otherwise

 Description
   Initializes the specified LCD display.

   Exits sleep mode, configures 16-bit RGB565 pixel format,
   sets the appropriate display orientation, and enables
   the display output.

   Configures the kitchen LCD in landscape orientation
   and the fridge LCD in portrait orientation.
****************************************************************************/
bool LCD_Init(LCD_Display_t WhichDisplay) {
    bool returnVal = true;

    // Check if LCD display is valid
    if (false == isLCD_DisplayLegal(WhichDisplay)) {
        returnVal = false;
    } else {
        // Exit sleep mode
        LCD_SendCommandWithData(WhichDisplay, 0x11, NULL, 0);
        LCD_DelayMs(LCD_SLPOUT_DELAY);

        // Set pixel format to 16 bits per pixel (RGB565)
        uint8_t pixelFormatData = 0x55;
        LCD_SendCommandWithData(WhichDisplay, 0x3A, &pixelFormatData, 1);
        
        // Set the orientation of the display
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

 Parameters
   WhichDisplay: Display on which to draw the pixel
   x: Horizontal pixel coordinate
   y: Vertical pixel coordinate
   color: Pixel color in RGB565 format

 Returns
   bool: True if the pixel was drawn successfully,
         false if the display or coordinates are invalid

 Description
   Draws a single pixel at the specified coordinates.

   Uses LCD_FillRectangle with identical start and end
   coordinates to draw a one-pixel rectangle.
****************************************************************************/
bool LCD_DrawPixel(LCD_Display_t WhichDisplay, uint16_t x, uint16_t y, uint16_t color) {
    return LCD_FillRectangle(WhichDisplay, x, y, x, y, color);
}

/****************************************************************************
 Function
   LCD_FillRectangle

 Parameters
   WhichDisplay: Display on which to draw the rectangle
   xStart: Leftmost pixel coordinate
   yStart: Topmost pixel coordinate
   xEnd: Rightmost pixel coordinate
   yEnd: Bottommost pixel coordinate
   color: Fill color in RGB565 format

 Returns
   bool: True if the drawing parameters are valid,
         false otherwise

 Description
   Draws a filled rectangle using the specified RGB565 color.

   Validates the display and rectangle coordinates, then
   configures the LCD address window for the drawing region.

   Sends the color as two bytes per pixel over SPI,
   keeping the display selected throughout the pixel transfer.

   Completes the transmission before deselecting the display.
****************************************************************************/
bool LCD_FillRectangle(LCD_Display_t WhichDisplay, uint16_t xStart, uint16_t yStart, uint16_t xEnd, uint16_t yEnd, uint16_t color) {
    bool returnVal = true;

    // Check if LCD display is valid
    if (false == isLCD_DisplayLegal(WhichDisplay)) {
        returnVal = false;
    } else {
        
        // Set the rectangular window to draw on and validate dimensions
        if (LCD_SetAddressWindow(WhichDisplay, xStart, yStart, xEnd, yEnd)) {

            // Initialize commands to begin drawing
            LCD_BeginPixelWrite(WhichDisplay);
            
            // Convert 16 bit color info into a 2-element 8 bit array
            uint8_t pixelData[2] = {LCD_getHighByte(color), LCD_getLowByte(color)};

            // Calculate amount of pixels to send
            uint32_t pixelsRemaining = (uint32_t)(xEnd - xStart + 1) * (yEnd - yStart + 1);

            // Keep writing pixels until window is filled
            while (pixelsRemaining > 0) {
                LCD_WritePixelChunk(pixelData, 2);
                pixelsRemaining --;
            }

            // Declare drawing finished and wait for entire transmission to finish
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

 Parameters
   WhichDisplay: Display to fill
   color: Fill color in RGB565 format

 Returns
   bool: True if the drawing operation is valid,
         false otherwise

 Description
   Fills the entire selected LCD with a single color.

   Retrieves the display dimensions based on its orientation
   and calls LCD_FillRectangle to cover the full screen.

   Supports both landscape and portrait display layouts.
****************************************************************************/
bool LCD_FillScreen(LCD_Display_t WhichDisplay, uint16_t color) {

    // Check if LCD display is valid
    if (false == isLCD_DisplayLegal(WhichDisplay)) {
        return false;
    }

    // Get dimensions for display
    uint16_t width;
    uint16_t height;
    LCD_getDimensions(WhichDisplay, &width, &height);

    // Fill the entire display one color
    return LCD_FillRectangle(WhichDisplay, 0, 0, width - 1, height - 1, color);
}

/****************************************************************************
 Function
   LCD_DrawChar

 Parameters
   WhichDisplay: Display on which to draw the character
   x: Starting horizontal coordinate
   y: Starting vertical coordinate
   character: ASCII character to draw
   textColor: Character color in RGB565 format
   backgroundColor: Background color in RGB565 format
   scale: Integer scaling factor for the character

 Returns
   bool: True if the character and drawing coordinates are valid,
         false otherwise

 Description
   Draws a single ASCII character using the FontStuff library.

   Determines the visible character width to support proportional
   character spacing, with one additional blank column.

   Scales each font pixel horizontally and vertically,
   then transmits the character as RGB565 pixel data.

   Uses the specified background color for unlit pixels.
****************************************************************************/
bool LCD_DrawChar(LCD_Display_t WhichDisplay, uint16_t x, uint16_t y, char character, uint16_t textColor, uint16_t backgroundColor, uint8_t scale) {
    bool returnVal = true;
    unsigned char glyph = (unsigned char)character;

    // Check if display, ASCII character, and the chosen scale is valid
    if (false == isLCD_DisplayLegal(WhichDisplay) || glyph < 32 || glyph > 126 || scale == 0) {
        returnVal = false;
    } else {

        // Determine the visible width of the character in the font
        uint8_t left;
        uint8_t width;
        LCD_GetGlyphBounds(glyph, &left, &width);
        
        // Add one blank column for character spacing; spaces occupy four columns
        uint32_t drawColumns = (glyph == ' ') ? 4 : (uint32_t)width + 1;

        // Calculate the drawing window based on the scaled character dimensions
        uint32_t xEnd = (uint32_t)x + drawColumns * scale - 1;
        uint32_t yEnd = (uint32_t)y + 8U * scale - 1;

        // Validate coordinate range before configuring the LCD address window
        if (xEnd > UINT16_MAX || yEnd > UINT16_MAX) {
            returnVal = false;
        } else if (LCD_SetAddressWindow(WhichDisplay, x, y, xEnd, yEnd)) {

            // Command to start drawing on the display
            LCD_BeginPixelWrite(WhichDisplay);

            // Set the appropriate colors to the 2-element 8-bit array
            uint8_t textData[2] = {LCD_getHighByte(textColor), LCD_getLowByte(textColor)};
            uint8_t backgroundData[2] = {LCD_getHighByte(backgroundColor), LCD_getLowByte(backgroundColor)};
        
            // Write each row of the 8x8 font
            for (uint8_t row = 0; row < 8; row++) {
                uint8_t rowBits = getFontLine(glyph, row);

                // Repeat each font row vertically according to the scale
                for (uint8_t rowScale = 0; rowScale < scale; rowScale++) {

                    // Write to each visible character columns and the trailing spacing column
                    for (uint8_t col = 0; col < drawColumns; col++) {
                        
                        // Select text color for lit pixels and background color otherwise
                        bool isLit = (col < width) && (rowBits & (1U << (left + col)));
                        const uint8_t * pixelData = isLit ? textData : backgroundData;

                        // Repeat each font pixel horizontally according to the scale
                        for (uint8_t colScale = 0; colScale < scale; colScale++) {
                            LCD_WritePixelChunk(pixelData, 2);
                        }
                    }
                }
            }

            // Finish transmitting the character before releasing the display
            LCD_EndPixelWrite();
        } else {
            returnVal = false;
        }
    }

    return returnVal;
}

/****************************************************************************
 Function
   LCD_DrawText

 Parameters
   WhichDisplay: Display on which to draw the text
   xStart: Left boundary of the text area
   yStart: Top boundary of the text area
   xEnd: Right boundary of the text area
   yEnd: Bottom boundary of the text area
   text: Null-terminated string to display
   textColor: Text color in RGB565 format
   backgroundColor: Background color in RGB565 format
   scale: Integer scaling factor for the text
   alignment: Left, center, or right text alignment

 Returns
   bool: True if the entire string was drawn successfully,
         false if validation fails or the text cannot fit

 Description
   Draws text within a rectangular display region.

   Calculates character widths using the proportional font
   and determines how many characters fit on each line.

   Wraps text at word boundaries when possible and supports
   explicit newline characters.

   Calls LCD_DrawTextLine to position and draw each line
   according to the requested alignment.

   Returns false if the entire string cannot fit within
   the specified drawing region.
****************************************************************************/
bool LCD_DrawText(LCD_Display_t WhichDisplay, uint16_t xStart, uint16_t yStart, uint16_t xEnd, uint16_t yEnd, const char *text, uint16_t textColor, 
                    uint16_t backgroundColor, uint8_t scale, LCD_Alignment_t alignment) {
    bool returnVal = true;

    // Validate the display, text pointer, scale, and requested alignment
    if (false == isLCD_DisplayLegal(WhichDisplay) || text == NULL || scale == 0 
        || (alignment != LCD_ALIGN_LEFT && alignment != LCD_ALIGN_CENTER && alignment != LCD_ALIGN_RIGHT)) {
        returnVal = false;
    } else {

        // Get the dimensions of the display
        uint16_t displayWidth;
        uint16_t displayHeight;
        LCD_getDimensions(WhichDisplay, &displayWidth, &displayHeight);

        // Validate the text region against the selected display dimensions
        if (xStart > xEnd || yStart > yEnd || xEnd >= displayWidth || yEnd >= displayHeight) {
            returnVal = false;
        } else {

            // Determine the text area to write in
            uint32_t areaWidth = (uint32_t)xEnd - xStart + 1;
            uint32_t areaHeight = (uint32_t)yEnd - yStart + 1;

            // Calculate the maximum number of text lines that fit vertically
            uint32_t charHeight = (8 + 2) * scale;
            uint32_t lineSpacing = 2 * scale;
            uint32_t maxLines = (areaHeight + lineSpacing) / (charHeight + lineSpacing);

            uint32_t textIndex = 0;
            uint32_t currentY = yStart;

            // Check if text can fit in text area
            if (maxLines == 0) {
                returnVal = false;
            } else {

                // Process each line until the text ends or the vertical space runs out
                for (uint32_t line = 0; line < maxLines && text[textIndex] != '\0'; line++) {

                    uint32_t lineLength = 0;
                    bool wrappedAtSpace = false;

                    // Count characters that fit within the available horizontal space using proportional character widths
                    uint32_t maxCharsPerLine = 0;
                    uint32_t lineWidth = 0;
                    while (text[textIndex + maxCharsPerLine] != '\0' && text[textIndex + maxCharsPerLine] != '\n') {
                        uint32_t advance = LCD_GetCharAdvance((unsigned char)text[textIndex + maxCharsPerLine], scale);

                        // Stop if the next character is invalid or exceeds the line width
                        if (advance == 0 || lineWidth + advance > areaWidth) {
                            break;
                        }

                        lineWidth += advance;
                        maxCharsPerLine++;
                    }

                    // Reject text if not a single character can fit on the line
                    if (maxCharsPerLine == 0 && text[textIndex] != '\n') {
                        returnVal = false;
                        break;
                    }
                    lineLength = maxCharsPerLine;

                    // If a word is cut off, search backward for a space to wrap at
                    if (text[textIndex + lineLength] != '\0' && text[textIndex + lineLength] != '\n' && text[textIndex + lineLength] != ' ' && text[textIndex + lineLength - 1] != ' ') {

                        uint32_t searchLength = lineLength;

                        // Find the last space within the characters that fit
                        while (searchLength > 0 && text[textIndex + searchLength - 1] != ' ') {
                            searchLength--;
                        }

                        // Wrap before the final word when a suitable space exists
                        if (searchLength > 1 && text[textIndex + searchLength - 2] != ' ') {
                            lineLength = searchLength - 1;
                            wrappedAtSpace = true;
                        }
                    }

                    // Skip a separator space immediately following a full line
                    if (lineLength == maxCharsPerLine && text[textIndex + lineLength] == ' ' && text[textIndex + lineLength + 1] != '\0') {
                        wrappedAtSpace = true;
                    }

                    // Draw the current line using the requested horizontal alignment
                    if (!LCD_DrawTextLine(WhichDisplay, xStart, (uint16_t)currentY, (uint16_t)areaWidth, text + textIndex, lineLength, textColor, backgroundColor, scale, alignment)) {
                        returnVal = false;
                        break;
                    }

                    // Move the string index past the characters that were drawn
                    textIndex += lineLength;

                    // Skip the space used to separate wrapped lines or newline command
                    if (wrappedAtSpace || text[textIndex] == '\n') {
                        textIndex++;
                    }

                    // Move to the next line's vertical drawing position
                    currentY += charHeight + lineSpacing;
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

 Parameters
   WhichDisplay: Display on which to draw the bitmap
   x: Starting horizontal coordinate
   y: Starting vertical coordinate
   bitmap: Pointer to the compressed bitmap descriptor
   backgroundColor: RGB565 color used for transparent pixels

 Returns
   bool: True if the bitmap and drawing coordinates are valid,
         false otherwise

 Description
   Draws a run-length encoded RGB565 bitmap on the selected LCD.

   Configures the drawing window using the bitmap dimensions,
   then decompresses each run into its corresponding pixels.

   Each run contains a pixel count followed by an RGB565 color.
   Transparent pixels are replaced with the supplied background
   color.
****************************************************************************/
bool LCD_DrawBitmap(LCD_Display_t WhichDisplay, uint16_t x, uint16_t y, const LCD_Bitmap_t *bitmap, uint16_t backgroundColor) {
    bool returnVal = true;

    // Check if the display and the bitmap pointer are valid
    if (false == isLCD_DisplayLegal(WhichDisplay) || bitmap == NULL) {
        returnVal = false;
    } else {

        // Calculate the bottom-right corner from the bitmap dimensions
        uint32_t xEnd = (uint32_t)x + bitmap->width - 1;
        uint32_t yEnd = (uint32_t)y + bitmap->height - 1;

        // Set the drawing window and verify that the bitmap fits on screen
        if (!LCD_SetAddressWindow(WhichDisplay, x, y, xEnd, yEnd)) {
            returnVal = false;
        } else {

            // Begin drawing
            LCD_BeginPixelWrite(WhichDisplay);

            // Process each RLE pair
            for (uint16_t run = 0; run < bitmap->runCount; run++) {

                // Number of consecutive pixels
                uint16_t count = bitmap->runs[2 * run];

                // Color for the consecutive pixels
                uint16_t color = bitmap->runs[2 * run + 1];

                // Replace the transparent color with the wanted background color
                if (color == LCD_TRANSPARENT_COLOR) {
                    color = backgroundColor;
                }

                // Convert 16 bit color info to 2-element 8 bit array
                uint8_t pixelData[2] = {
                    LCD_getHighByte(color),
                    LCD_getLowByte(color)
                };

                // Send the same color for every consecutive pixel
                for (uint16_t i = 0; i < count; i++) {
                    LCD_WritePixelChunk(pixelData, 2);
                }
            }

            // Wait for transmission to finish before releasing display
            LCD_EndPixelWrite();
        }
    }

    return returnVal;
}

/****************************************************************************
 Function
   LCD_DrawOutlineRectangle

 Parameters
   WhichDisplay: Display on which to draw the outline
   xStart: Leftmost coordinate of the rectangle
   yStart: Topmost coordinate of the rectangle
   xEnd: Rightmost coordinate of the rectangle
   yEnd: Bottommost coordinate of the rectangle
   color: Outline color in RGB565 format
   thickness: Border thickness in pixels

 Returns
   bool: True if all four borders were drawn successfully,
         false otherwise

 Description
   Draws a rectangular outline with a specified thickness.

   Uses LCD_FillRectangle to draw the top, right, bottom,
   and left borders of the rectangle.

   Leaves the interior unchanged and returns false if any
   border cannot be drawn.
****************************************************************************/
bool LCD_DrawOutlineRectangle(LCD_Display_t WhichDisplay, uint16_t xStart, uint16_t yStart, uint16_t xEnd, uint16_t yEnd,
    uint16_t color, uint8_t thickness) {
    bool returnVal = true;

    // Draw top border and validate dimensions
    if (!LCD_FillRectangle(WhichDisplay, xStart, yStart, xEnd, yStart + thickness - 1, color)) {
        returnVal = false;
    }

    // Draw right border and validate dimensions
    if (!LCD_FillRectangle(WhichDisplay, xEnd - thickness + 1, yStart, xEnd, yEnd, color)) {
        returnVal = false;
    }

    // Draw bottom border and validate dimensions
    if (!LCD_FillRectangle(WhichDisplay, xStart, yEnd - thickness + 1, xEnd, yEnd, color)) {
        returnVal = false;
    }

    // Draw left border and validate dimensions
    if (!LCD_FillRectangle(WhichDisplay, xStart, yStart, xStart + thickness - 1, yEnd, color)) {
        returnVal = false;
    }

    return returnVal;
}

/****************************************************************************
 Function
   LCD_Blackout

 Parameters
   WhichDisplay: Display to black out

 Description
   Clears the selected LCD by filling the entire screen
   with black (RGB565 value 0x0000).

   Provides the appearance of a turned-off display without
   disabling the LCD controller or backlight.
****************************************************************************/
void LCD_Blackout(LCD_Display_t WhichDisplay) {
    LCD_FillScreen(WhichDisplay, 0x0000);
}

/****************************************************************************
 Function
   LCD_DrawCircle

 Parameters
   WhichDisplay: Display on which to draw the circle
   centerX: Horizontal coordinate of the circle center
   centerY: Vertical coordinate of the circle center
   radius: Circle radius in pixels
   color: Circle color in RGB565 format
   filled: True for a filled circle, false for an outline

 Returns
   bool: True if all drawing operations succeeded,
         false otherwise

 Description
   Draws a filled or outlined circle using the midpoint
   circle algorithm.

   For filled circles, draws horizontal lines between
   symmetric points using LCD_FillRectangle.

   For outlined circles, draws the eight symmetric pixels
   around the circumference.
****************************************************************************/
bool LCD_DrawCircle(LCD_Display_t WhichDisplay, uint16_t centerX, uint16_t centerY, uint16_t radius, uint16_t color, bool filled) {

    bool returnVal = true;

    // Initialize the midpoint circle algorithm
    int32_t x = 0;
    int32_t y = radius;
    int32_t decision = 1 - radius;

    // Calculate points for one octant of the circle
    while (x <= y) {

        // For filled circles
        if (filled) {

            // Draw horizontal spans between the symmetric circle points to fill interior
            if (!LCD_FillRectangle(WhichDisplay, centerX - y, centerY + x, centerX + y, centerY + x, color)) returnVal = false;
            if (!LCD_FillRectangle(WhichDisplay, centerX - y, centerY - x, centerX + y, centerY - x, color)) returnVal = false;
            if (!LCD_FillRectangle(WhichDisplay, centerX - x, centerY + y, centerX + x, centerY + y, color)) returnVal = false;
            if (!LCD_FillRectangle(WhichDisplay, centerX - x, centerY - y, centerX + x, centerY - y, color)) returnVal = false;
        
        // For outlines
        } else {

            // Draw eight symmetrical points around the circle
            int32_t dx[8] = { x, -x, x, -x, y, -y, y, -y };
            int32_t dy[8] = { y, y, -y, -y, x, x, -x, -x };

            // Draw each symmetric point as a single pixel
            for (uint8_t i = 0; i < 8; i++) {
                uint16_t px = centerX + dx[i];
                uint16_t py = centerY + dy[i];

                if (!LCD_DrawPixel(WhichDisplay, px, py, color)) {
                    returnVal = false;
                }
            }
        }

        // Move one pixel horizontally to calculate the next circle points
        x++;

        // Use the midpoint decision variable to determine whether the next point should also move one pixel vertically
        if (decision < 0) {

            // Midpoint is inside the circle; keep the current y coordinate
            decision += 2 * x + 1;
        } else {

            // Midpoint is outside the circle; move one pixel inward vertically
            y--;
            decision += 2 * (x - y) + 1;
        }
    }

    return returnVal;
}

/****************************************************************************
 Function
   drawButton

 Parameters
   WhichDisplay: Display on which to draw the button
   centerX: Horizontal coordinate of the button center
   centerY: Vertical coordinate of the button center
   radius: Outer radius of the button
   buttonColor: RGB565 color of the button
   backgroundColor: RGB565 color of the inner outline

 Description
   Draws a circular button graphic using three concentric
   circles.

   Draws a filled outer circle, a smaller contrasting
   circular outline, and a filled inner circle to create
   a layered button appearance.
****************************************************************************/
void drawButton(LCD_Display_t WhichDisplay, uint16_t centerX, uint16_t centerY, uint16_t radius, uint16_t buttonColor, uint16_t backgroundColor) {
    
    // Draw the filled outer circle
    LCD_DrawCircle(WhichDisplay, centerX, centerY, radius, buttonColor, true);

    // Draw the contrasting circle outline inside the button
    LCD_DrawCircle(WhichDisplay, centerX, centerY, radius - 3, backgroundColor, false);

    // Fill the button center
    LCD_DrawCircle(WhichDisplay, centerX, centerY, radius - 6, buttonColor, true);
}

/*---------------------------- Private Helpers ----------------------------*/
/****************************************************************************
 Function
   isLCD_DisplayLegal

 Parameters
   WhichDisplay: Display identifier to validate

 Returns
   bool: True if the display is Kitchen or Fridge,
         false otherwise

 Description
   Checks whether the specified display identifier
   corresponds to one of the two supported LCD displays.
****************************************************************************/
static bool isLCD_DisplayLegal(LCD_Display_t WhichDisplay) {
    return (WhichDisplay == LCD_KITCHEN || WhichDisplay == LCD_FRIDGE);
}

/****************************************************************************
 Function
   LCD_SelectDisplay

 Parameters
   WhichDisplay: Display to select for SPI communication

 Returns
   bool: True if the display identifier is valid,
         false otherwise

 Description
   Selects the specified LCD for SPI communication.

   Deasserts both chip-select lines before asserting
   the selected display's CS line.

   Introduces a delay when switching between displays
   and tracks the most recently selected display.
****************************************************************************/
static bool LCD_SelectDisplay(LCD_Display_t WhichDisplay) {
    bool returnVal = true;
    
    // Check if display is valid
    if (false == isLCD_DisplayLegal(WhichDisplay)) {
        returnVal = false;
    } else {
        
        // Make sure both displays are released first
        LCD_DeselectDisplays();

        // Allow a delay when switching to a new display
        if (lastActive != WhichDisplay) {
            LCD_DelayMs(6);
        }

        // Assert the selected display's chip select pin
        if (LCD_KITCHEN == WhichDisplay) {
            *clrLATRegisters[Kitchen_CSPin] = mapPinMap2BitPosn[Kitchen_CSPin];
        } else {
            *clrLATRegisters[Fridge_CSPin] = mapPinMap2BitPosn[Fridge_CSPin];
        }

        // Remember the selected display for subsequent operations
        lastActive = WhichDisplay;
    }

    return returnVal;
}

/****************************************************************************
 Function
   LCD_DeselectDisplays

 Description
   Deasserts the active-low chip-select lines of both
   LCD displays.

   Prevents either display from accepting SPI commands
   until explicitly selected again.
****************************************************************************/
static void LCD_DeselectDisplays(void) {
    *setLATRegisters[Kitchen_CSPin] = mapPinMap2BitPosn[Kitchen_CSPin]; // deassert Kitchen CS
    *setLATRegisters[Fridge_CSPin] = mapPinMap2BitPosn[Fridge_CSPin]; // deassert Fridge CS
}

/****************************************************************************
 Function
   LCD_SendCommandWithData

 Parameters
   WhichDisplay: Display to receive the command
   cmd: LCD command byte to transmit
   data: Pointer to optional command data
   length: Number of data bytes to transmit

 Returns
   bool: True if the display and data parameters are valid,
         false otherwise

 Description
   Sends a command and its associated data to the selected LCD.

   Sets the shared DC pin low for command mode and selects
   the requested display using its chip-select line.

   Transmits the command over SPI, then switches to data
   mode and transmits the specified data bytes.

   Waits for each transmission to complete before
   deselecting the display.
****************************************************************************/
static bool LCD_SendCommandWithData(LCD_Display_t WhichDisplay, uint8_t cmd, const uint8_t *data, uint16_t length) {
    bool returnVal = true;

    // Check if display is valid
    if (false == isLCD_DisplayLegal(WhichDisplay) || (data == NULL && length > 0)) {
        returnVal = false;
    } else {

        // Set DC pin low for command mode
        *clrLATRegisters[DCPin] = mapPinMap2BitPosn[DCPin];

        // Select the display to send command to 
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

 Parameters
   milliseconds: Requested delay duration in milliseconds

 Description
   Performs a delay using the PIC32 Core Timer.

   Converts the requested delay into Core Timer counts
   based on the system clock frequency.

   Waits until the elapsed timer count reaches the
   requested duration.
****************************************************************************/
static void LCD_DelayMs(uint16_t milliseconds) {

    // Record the starting Core Timer count
    uint32_t startTime = _CP0_GET_COUNT();

    // Convert milliseconds to Core Timer counts
    uint32_t delayCounts = milliseconds * MS_SCALE;

    // Wait until the requested number of counts has elapsed
    while ((_CP0_GET_COUNT() - startTime) < delayCounts);
}


/****************************************************************************
 Function
   LCD_getDimensions

 Parameters
   WhichDisplay: Display whose dimensions are requested
   width: Pointer to store the display width
   height: Pointer to store the display height

 Description
   Retrieves the pixel dimensions of the selected LCD.

   Returns landscape dimensions (480x320) for the kitchen
   display and portrait dimensions (320x480) for the fridge.
****************************************************************************/
static void LCD_getDimensions(LCD_Display_t WhichDisplay, uint16_t *width, uint16_t *height) {

    // Assign dimensions based on the display orientation
    if (LCD_KITCHEN == WhichDisplay) {
        *width = LCD_LONG_SIDE;
        *height = LCD_SHORT_SIDE;
    } else {
        *width = LCD_SHORT_SIDE;
        *height = LCD_LONG_SIDE;
    }
}

/****************************************************************************
 Function
   LCD_getHighByte

 Parameters
   value: 16-bit value to extract from

 Returns
   uint8_t: Most significant 8 bits of the input value

 Description
   Extracts the high byte of a 16-bit value by shifting
   it right by 8 bits and masking the result.
****************************************************************************/
static uint8_t LCD_getHighByte(uint16_t value) {
    return (value >> 8) & 0xFF;
}

/****************************************************************************
 Function
   LCD_getLowByte

 Parameters
   value: 16-bit value to extract from

 Returns
   uint8_t: Least significant 8 bits of the input value

 Description
   Extracts the low byte of a 16-bit value by masking
   off the upper 8 bits.
****************************************************************************/
static uint8_t LCD_getLowByte(uint16_t value) {
    return value & 0xFF;
}

/****************************************************************************
 Function
   LCD_SetAddressWindow

 Parameters
   WhichDisplay: Display on which to set the address window
   xStart: Leftmost pixel coordinate
   yStart: Topmost pixel coordinate
   xEnd: Rightmost pixel coordinate
   yEnd: Bottommost pixel coordinate

 Returns
   bool: True if the display and coordinates are valid,
         false otherwise

 Description
   Configures a rectangular pixel drawing region on the LCD.

   Validates the coordinates against the selected display's
   dimensions and ensures the start coordinates do not
   exceed the end coordinates.

   Sends the column address command (0x2A) followed by
   the row address command (0x2B).

   Each coordinate is transmitted as a high-byte and
   low-byte pair.
****************************************************************************/
static bool LCD_SetAddressWindow(LCD_Display_t WhichDisplay, uint16_t xStart, uint16_t yStart, uint16_t xEnd, uint16_t yEnd) {
    bool returnVal = true;

    // Check if the display valid
    if (false == isLCD_DisplayLegal(WhichDisplay)) {
        returnVal = false;
    } else {

        // Get the orientation dimensions of the display
        uint16_t width;
        uint16_t height;
        LCD_getDimensions(WhichDisplay, &width, &height);

        // Check if address window fits in display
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

 Parameters
   WhichDisplay: Display to receive pixel data

 Returns
   bool: True if the display identifier is valid,
         false otherwise

 Description
   Prepares the selected LCD to receive pixel data.

   Sets the shared DC pin low for command mode and
   asserts the selected display's chip-select line.

   Sends the memory write command (0x2C) over SPI,
   then sets DC high for pixel data transmission.

   Leaves the selected display active so pixel data
   can be streamed without repeatedly toggling CS.
****************************************************************************/
static bool LCD_BeginPixelWrite(LCD_Display_t WhichDisplay) {
    bool returnVal = true;

    // Check if display is legal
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

 Parameters
   data: Pointer to the bytes to transmit
   length: Number of bytes to transmit

 Returns
   bool: True if the input parameters are valid and the
         bytes were queued, false otherwise

 Description
   Queues pixel data bytes for transmission over SPI1.

   Waits whenever the transmit FIFO is full before
   adding another byte.

   Discards received SPI data to prevent the receive
   FIFO from accumulating unused bytes.

   Allows continuous pixel transmission while the
   selected LCD remains active.

 Notes
   Requires LCD_BeginPixelWrite to have been called.

   Does not wait for all queued bytes to finish shifting
   out. LCD_EndPixelWrite handles transmission completion.
****************************************************************************/
static bool LCD_WritePixelChunk(const uint8_t *data, uint16_t length) {

    // Reject a null data pointer when bytes must be transmitted
    if (NULL == data && length > 0) {
        return false;
    }

    // Queue each byte for transmission
    for (uint16_t i = 0; i < length; i++) {

        // Wait until the transmit FIFO has space
        while (SPI1STATbits.SPITBF);

        // Queue the next byte
        SPIOperate_SPI1_Send8(data[i]);

        // Discard any received bytes since LCD data is transmit-only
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
   Completes the current LCD pixel transmission.

   Waits until the SPI transmit FIFO and shift register
   are empty, ensuring all queued bytes have been sent.

   Discards any remaining received data before
   deasserting both LCD chip-select lines.

 Notes
   Must be called after pixel data has been queued,
   before communicating with another SPI device.
****************************************************************************/
static void LCD_EndPixelWrite(void) {

    // Wait until both the shift register and transmit FIFO are empty
    while (!SPI1STATbits.SRMT || !SPI1STATbits.SPITBE);

    // Discard any remaining received SPI data
    while (!SPI1STATbits.SPIRBE) {
        (void) SPI1BUF;
    }

    // Release the display only after transmission is complete
    LCD_DeselectDisplays();
}

/****************************************************************************
 Function
   LCD_DrawTextLine

 Parameters
   WhichDisplay: Display on which to draw the text
   xStart: Left boundary of the text region
   y: Vertical coordinate of the text line
   areaWidth: Width of the available text region
   text: Pointer to the characters to draw
   length: Number of characters to draw
   textColor: Text color in RGB565 format
   backgroundColor: Background color in RGB565 format
   scale: Integer scaling factor for text
   alignment: Left, center, or right alignment

 Returns
   bool: True if all characters were drawn successfully,
         false otherwise

 Description
   Draws a single line of text within a specified width.

   Calculates the total line width using proportional
   character spacing.

   Determines the starting horizontal coordinate based
   on the requested alignment.

   Draws characters sequentially using LCD_DrawChar,
   advancing the drawing position after each character.
****************************************************************************/
static bool LCD_DrawTextLine(LCD_Display_t WhichDisplay, uint16_t xStart, uint16_t y, uint16_t areaWidth, const char * text, uint32_t length, 
                                uint16_t textColor, uint16_t backgroundColor, uint8_t scale, LCD_Alignment_t alignment) {
    
    bool returnVal = true;
    
    // Validate display, text pointer, and scaling factor
    if (false == isLCD_DisplayLegal(WhichDisplay) || text == NULL || scale == 0) {
        returnVal = false;
    } else {

        // Calculate the total line width using proportional character spacing
        uint32_t lineWidth = 0;

        for (uint32_t i = 0; i < length; i++) {
            lineWidth += LCD_GetCharAdvance((unsigned char)text[i], scale);
        }

        uint32_t currentX;

        // Only draw the line if it fits within the available width
        if (lineWidth <= areaWidth) {
            
            // Determine the starting X coordinate based on alignment
            if (LCD_ALIGN_LEFT == alignment) {
                currentX = xStart;
            } else if (LCD_ALIGN_CENTER == alignment) {
                currentX = xStart + (areaWidth - lineWidth) / 2;
            } else {
                currentX = xStart + areaWidth - lineWidth;
            }

            // Draw each character and advance to the next character position
            for (uint32_t i = 0; i < length; i++) {
                if (!LCD_DrawChar(WhichDisplay, currentX, y, text[i], textColor, backgroundColor, scale)) {
                    returnVal = false;
                    break;
                }

                currentX += LCD_GetCharAdvance((unsigned char)text[i], scale);
            }
        } else {
            returnVal = false;
        }
    }

    return returnVal;
}

/****************************************************************************
 Function
   LCD_GetGlyphBounds

 Parameters
   character: ASCII character to inspect
   left: Pointer to store the leftmost occupied column
   width: Pointer to store the number of occupied columns

 Description
   Determines the horizontal bounds of an 8x8 font glyph.

   Scans all eight rows of the character bitmap to find
   the leftmost and rightmost columns containing lit pixels.

   Calculates the visible width of the character, excluding
   unused columns on either side.

   Returns a left offset and width of zero for an empty glyph.
****************************************************************************/
static void LCD_GetGlyphBounds(unsigned char character, uint8_t *left, uint8_t *width) {
    
    // Initialize bounds to detect the first lit pixel
    uint8_t minCol = 8;
    uint8_t maxCol = 0;

    // Examine every row and column of the 8x8 character
    for (uint8_t row = 0; row < 8; row++) {
        uint8_t bits = getFontLine(character, row);

        for (uint8_t col = 0; col < 8; col++) {

            // Check whether the current column contains a lit pixel
            if (bits & (1U << col)) {

                // Update the leftmost and rightmost occupied columns
                if (col < minCol) minCol = col;
                if (col > maxCol) maxCol = col;
            }
        }
    }

    // Return zero width if no lit pixels were found
    if (minCol == 8) {
        *left = 0;
        *width = 0;

    // Calculate the visible glyph width, including both endpoints
    } else {
        *left = minCol;
        *width = maxCol - minCol + 1;
    }
}

/****************************************************************************
 Function
   LCD_GetCharAdvance

 Parameters
   character: ASCII character whose width is requested
   scale: Integer scaling factor for the character

 Returns
   uint32_t: Horizontal advance in pixels,
             or zero for an unsupported character

 Description
   Calculates the horizontal spacing required for a character.

   Returns zero for unsupported ASCII characters and
   reserves four columns for space characters.

   For other characters, uses the visible glyph width
   plus one additional column for spacing.

   Multiplies the resulting width by the requested scale.
****************************************************************************/
static uint32_t LCD_GetCharAdvance(unsigned char character, uint8_t scale) {
    
    // Reject characters outside the supported printable ASCII range
    if (character < 32 || character > 126) {
        return 0;
    }

    // Reserve four scaled columns for spaces
    if (character == ' ') {
        return 4U * scale;
    }

    // Determine the visible width of the character
    uint8_t left;
    uint8_t width;
    LCD_GetGlyphBounds(character, &left, &width);

    // Include one additional spacing column and apply scaling
    return ((uint32_t)width + 1U) * scale;
}