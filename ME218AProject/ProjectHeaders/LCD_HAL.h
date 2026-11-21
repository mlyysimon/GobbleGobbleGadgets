/****************************************************************************
 Module
   LCD_HAL.h

 Description
   Public interface for controlling two ST7796S SPI LCD displays.

   Defines display identifiers, text alignment options, and
   compressed bitmap structures.

   Provides initialization and graphics functions for drawing
   pixels, rectangles, circles, text, and bitmaps.
****************************************************************************/

#ifndef LCD_HAL_H
#define	LCD_HAL_H

/*----------------------------- Include Files -----------------------------*/

#include <stdbool.h>
#include <stdint.h>
#include "PIC32_SPI_HAL.h"

/*------------------------------ Public Types -----------------------------*/

// Identifiers for the two LCD displays sharing SPI1
typedef enum {
    LCD_KITCHEN = 0,
    LCD_FRIDGE = 1
} LCD_Display_t;

// Supported horizontal text alignment options
typedef enum {
    LCD_ALIGN_LEFT,
    LCD_ALIGN_CENTER,
    LCD_ALIGN_RIGHT
} LCD_Alignment_t;

// Descriptor for a run-length encoded RGB565 bitmap
typedef struct {
    uint16_t width;             // Bitmap width in pixels
    uint16_t height;            // Bitmap height in pixels
    const uint16_t *runs;       // Alternating pixel count and color info array
    uint16_t runCount;          // Number of count/color pairs
} LCD_Bitmap_t;

/*------------------------- Function Prototypes ---------------------------*/
/****************************************************************************
 Function
   LCD_GPIOInit

 Parameters
   Which_KCSPin: GPIO pin assigned to the kitchen display CSq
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
void LCD_GPIOInit(SPI_PinMap_t Which_KCSPin, SPI_PinMap_t Which_FCSPin, SPI_PinMap_t Which_DCPin);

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
void LCD_SoftwareReset(void);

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
bool LCD_Init(LCD_Display_t WhichDisplay);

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
bool LCD_DrawPixel(LCD_Display_t WhichDisplay, uint16_t x, uint16_t y, uint16_t color);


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
bool LCD_FillRectangle(LCD_Display_t WhichDisplay, uint16_t xStart, uint16_t yStart, uint16_t xEnd, uint16_t yEnd, uint16_t color);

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
bool LCD_FillScreen(LCD_Display_t WhichDisplay, uint16_t color);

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

   Determines the visible glyph width to support proportional
   character spacing, with one additional blank column.

   Scales each font pixel horizontally and vertically,
   then transmits the character as RGB565 pixel data.

   Uses the specified background color for unlit pixels.
****************************************************************************/
bool LCD_DrawChar(LCD_Display_t WhichDisplay, uint16_t x, uint16_t y, char character, uint16_t textColor, uint16_t backgroundColor, uint8_t scale);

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
    uint16_t backgroundColor, uint8_t scale, LCD_Alignment_t alignment);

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
bool LCD_DrawBitmap(LCD_Display_t WhichDisplay, uint16_t x, uint16_t y, const LCD_Bitmap_t *bitmap, uint16_t backgroundColor);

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
    uint16_t color, uint8_t thickness);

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
void LCD_Blackout(LCD_Display_t WhichDisplay);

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

   Calculates symmetric points around the circle using
   integer arithmetic.

   For filled circles, draws horizontal lines between
   symmetric points using LCD_FillRectangle.

   For outlined circles, draws the eight symmetric pixels
   around the circumference.
****************************************************************************/
bool LCD_DrawCircle(LCD_Display_t WhichDisplay, uint16_t centerX, uint16_t centerY, uint16_t radius, uint16_t color, bool filled);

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
void drawButton(LCD_Display_t WhichDisplay, uint16_t centerX, uint16_t centerY, uint16_t radius, uint16_t buttonColor, uint16_t backgroundColor);

#endif	/* LCD_HAL_H */