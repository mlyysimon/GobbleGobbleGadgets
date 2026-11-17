/* 
 * File:   LCD_HAL.h
 * Author: Michelle
 *
 * Created on November 6, 2026
 */

#ifndef LCD_HAL_H
#define	LCD_HAL_H

#include <stdbool.h>
#include <stdint.h>
#include "PIC32_SPI_HAL.h"

// select if we're using fridge or kitchen display
typedef enum {
    LCD_KITCHEN = 0,
    LCD_FRIDGE = 1
} LCD_Display_t;

typedef enum {
    LCD_ALIGN_LEFT,
    LCD_ALIGN_CENTER,
    LCD_ALIGN_RIGHT
} LCD_Alignment_t;

typedef struct {
    uint16_t width;
    uint16_t height;
    const uint16_t *runs;
    uint16_t runCount;
} LCD_Bitmap_t;

/****************************************************************************
 Function
  LCD_GPIOInit

 Description
  Initializes the pins used for the LCD display. This function should be 
  called once at the beginning of the program.
****************************************************************************/
void LCD_GPIOInit(SPI_PinMap_t Which_KCSPin, SPI_PinMap_t Which_FCSPin, SPI_PinMap_t Which_DCPin);

/****************************************************************************
 Function
  LCD_SoftwareReset

 Description
  Resets software for LCD
****************************************************************************/
void LCD_SoftwareReset(void);

/****************************************************************************
 Function
  LCD_Init

 Description
  Initializes the LCD for the specified display (kitchen or fridge). This 
  function should be called once at the beginning of the program after 
  LCD_GPIOInit. Kitchen display is set into landscape mode, while fridge 
  display is set into portrait mode.
****************************************************************************/
bool LCD_Init(LCD_Display_t WhichDisplay);

/****************************************************************************
 Function
  LCD_DrawPixel

 Description
  Draw a single pixel on the display
****************************************************************************/
bool LCD_DrawPixel(LCD_Display_t WhichDisplay, uint16_t x, uint16_t y, uint16_t color);

/****************************************************************************
 Function
  LCD_FillRectangle

 Description
  Draw a rectangle on the display
****************************************************************************/
bool LCD_FillRectangle(LCD_Display_t WhichDisplay, uint16_t xStart, uint16_t yStart, uint16_t xEnd, uint16_t yEnd, uint16_t color);

/****************************************************************************
 Function
  LCD_FillScreen

 Description
  Fill the entire screen one color
****************************************************************************/
bool LCD_FillScreen(LCD_Display_t WhichDisplay, uint16_t color);

/****************************************************************************
 Function
  LCD_DrawChar

 Description
  Draw a single character using FontStuff
****************************************************************************/
bool LCD_DrawChar(LCD_Display_t WhichDisplay, uint16_t x, uint16_t y, char character, uint16_t textColor, uint16_t backgroundColor, uint8_t scale);

/****************************************************************************
 Function
  LCD_DrawString

 Description
  Draw a string of characters using FontStuff
****************************************************************************/
bool LCD_DrawString(LCD_Display_t WhichDisplay, uint16_t x, uint16_t y, const char *text, uint16_t textColor, uint16_t backgroundColor, uint8_t scale);

/****************************************************************************
 Function
  LCD_DrawText

 Description
  Draw a string of characters with alignment and wrapping
****************************************************************************/
bool LCD_DrawText(LCD_Display_t WhichDisplay, uint16_t xStart, uint16_t yStart, uint16_t xEnd, uint16_t yEnd, const char *text, uint16_t textColor, 
    uint16_t backgroundColor, uint8_t scale, LCD_Alignment_t alignment);

/****************************************************************************
 Function
  LCD_DrawBitmap

 Description
  Draw each pixel in a bitmap
****************************************************************************/
bool LCD_DrawBitmap(LCD_Display_t WhichDisplay, uint16_t x, uint16_t y, const LCD_Bitmap_t *bitmap, uint16_t backgroundColor);

/****************************************************************************
 Function
  LCD_DrawOutlineRectangle

 Description
  Draw a rectangular outline of variable thickness and color
****************************************************************************/
bool LCD_DrawOutlineRectangle(LCD_Display_t WhichDisplay, uint16_t xStart, uint16_t yStart, uint16_t xEnd, uint16_t yEnd,
    uint16_t color, uint8_t thickness);

/****************************************************************************
 Function
  LCD_Blackout

 Description
  Blackens display (fake display off)
****************************************************************************/
void LCD_Blackout(LCD_Display_t WhichDisplay);

/****************************************************************************
 Function
  LCD_DrawCircle

 Description
  Draw a filled or outlined circle using the midpoint circle algorithm
****************************************************************************/
bool LCD_DrawCircle(LCD_Display_t WhichDisplay, uint16_t centerX, uint16_t centerY, uint16_t radius, uint16_t color, bool filled);

/****************************************************************************
 Function
  drawButton

 Description
  Draw a button
****************************************************************************/
void drawButton(LCD_Display_t WhichDisplay, uint16_t centerX, uint16_t centerY, uint16_t radius, uint16_t buttonColor, uint16_t backgroundColor);

#endif	/* LCD_HAL_H */