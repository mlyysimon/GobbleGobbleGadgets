/****************************************************************************
 Module
     KitchenDisplay.c
 Description
     Kitchen graphics for ME218A Project
 History
 When           Who     What/Why
 -------------- ---     --------
  11/14/26      MS      Started Coding
*****************************************************************************/

/*----------------------------- Include Files -----------------------------*/
#include <xc.h>
#include <stdbool.h>
#include <stdint.h>    // uint8_t, uint16_t, etc.
#include "LCD_HAL.h"
#include "BITMAP.h"
#include "KitchenDisplay.h"

/*----------------------------- Module Defines ----------------------------*/
#define KITCHEN_BG_COLOR 0xF52B
#define SPEECH_BG_COLOR 0xf652
#define SPEECH_OUTLINE 0x48c1

#define BORDER_CONTRAST 0xA263
#define BORDER_SQUARE_SIZE 10
#define KITCHEN_WIDTH 480
#define KITCHEN_HEIGHT 320

static void Kitchen_DrawBubbleTailHelper(uint16_t x, uint16_t y, uint16_t tailWidth, uint16_t tailHeight, uint16_t color);
static void Kitchen_DrawBubbleTail(uint16_t x, uint16_t y, uint16_t tailWidth, uint16_t tailHeight, uint16_t fillColor, uint16_t borderColor, 
                                uint8_t thickness);
static void KitchenDisplay_DrawCheckeredBorder(void);
static void drawButton(uint16_t centerX, uint16_t centerY, uint16_t radius, uint16_t buttonColor, uint16_t backgroundColor);

/****************************************************************************
 Function
  WelcomeScreen

 Description
  Welcome screen graphics
****************************************************************************/
void WelcomeScreen(void) {
    // Fill the entire screen
    LCD_FillScreen(LCD_KITCHEN, KITCHEN_BG_COLOR);

    // Draw checkered border
    KitchenDisplay_DrawCheckeredBorder();

    // Welcome message
    LCD_DrawText(LCD_KITCHEN, 0, 40, KITCHEN_WIDTH - 1, 70, "Welcome to", SPEECH_OUTLINE, KITCHEN_BG_COLOR, 4, LCD_ALIGN_CENTER);
    LCD_DrawText(LCD_KITCHEN, 0, 80, KITCHEN_WIDTH - 1, 160, "Gobble Gobble's\nKitchen", 0xD800, KITCHEN_BG_COLOR, 6, LCD_ALIGN_CENTER);
    LCD_FillRectangle(LCD_KITCHEN, 30, 176, KITCHEN_WIDTH - 30, 178, SPEECH_OUTLINE);
    LCD_DrawBitmap(LCD_KITCHEN, 224, 160, Bitmap_Get(BITMAP_CHEF_HAT), KITCHEN_BG_COLOR);
    LCD_DrawText(LCD_KITCHEN, 0, 210, KITCHEN_WIDTH - 1, KITCHEN_HEIGHT - 2 * BORDER_SQUARE_SIZE - 5, "Press START\nto begin!", 0x000, KITCHEN_BG_COLOR, 5, LCD_ALIGN_CENTER);
    drawButton(445, 265, 15, 0x0000, KITCHEN_BG_COLOR);
}

/****************************************************************************
 Function
  KitchenDisplay_Init

 Description
  Kitchen screen background and initial message
****************************************************************************/
void KitchenDisplay_Init(void) {
    // Fill the entire content area of the screen
    LCD_FillRectangle(LCD_KITCHEN, 0, 2 * BORDER_SQUARE_SIZE + 4, KITCHEN_WIDTH - 1, KITCHEN_HEIGHT - 2 * BORDER_SQUARE_SIZE - 5, KITCHEN_BG_COLOR);

    // Draw the speech bubble
    LCD_FillRectangle(LCD_KITCHEN, 25, 45, 455, 185, SPEECH_BG_COLOR);
    LCD_DrawOutlineRectangle(LCD_KITCHEN, 20, 40, 460, 190, SPEECH_OUTLINE, 5);
    Kitchen_DrawBubbleTail(115, 186, 40, 20, SPEECH_BG_COLOR, SPEECH_OUTLINE, 5);
    LCD_DrawText(LCD_KITCHEN, 40, 60, 440, 170, "Hello there, young chef. My name is Chef Gobbles, welcome to my kitchen!", 0x0000, SPEECH_BG_COLOR, 4, LCD_ALIGN_LEFT);

    // Draw the turkey
    LCD_DrawBitmap(LCD_KITCHEN, 30, 210, Bitmap_Get(BITMAP_CHEF_GOBBLES), KITCHEN_BG_COLOR);

    // Create nameplate
    LCD_FillRectangle(LCD_KITCHEN, 120, 240, 250, 280, SPEECH_OUTLINE);
    LCD_DrawText(LCD_KITCHEN, 125, 250, 245, 275, "Master Chef\nGobble Gobbles", SPEECH_BG_COLOR, SPEECH_OUTLINE, 2, LCD_ALIGN_CENTER);

    // Phase Tracker
    LCD_DrawText(LCD_KITCHEN, 300, 255, 455, 275, "*------", SPEECH_OUTLINE, KITCHEN_BG_COLOR, 3, LCD_ALIGN_RIGHT);
}

/****************************************************************************
 Function
  KitchenDisplay_ShowMessage

 Description
  Writing new message on kitchen background
****************************************************************************/
void KitchenDisplay_ShowMessage(const char *message) {

    // clear out speech bubble
    LCD_FillRectangle(LCD_KITCHEN, 25, 45, 455, 185, SPEECH_BG_COLOR);
    
    // Display text
    LCD_DrawText(LCD_KITCHEN, 40, 60, 440, 170, message, 0x0000, SPEECH_BG_COLOR, 4, LCD_ALIGN_LEFT);
}

// Private

/****************************************************************************
 Function
  Kitchen_DrawBubbleTailHelper

 Description
  Helper to draw the tail of the speech bubble
****************************************************************************/
static void Kitchen_DrawBubbleTailHelper(uint16_t x, uint16_t y, uint16_t tailWidth, uint16_t tailHeight, uint16_t color) {
    for (uint16_t row = 0; row < tailHeight; row++) {
        uint16_t rowWidth = tailWidth - ((uint32_t)row * tailWidth / tailHeight);

        LCD_FillRectangle(LCD_KITCHEN, x, y + row, x + rowWidth - 1, y + row, color);
    }
}

/****************************************************************************
 Function
  Kitchen_DrawBubbleTail

 Description
  Actually draw the tail of the speech bubble
****************************************************************************/
static void Kitchen_DrawBubbleTail(uint16_t x, uint16_t y, uint16_t tailWidth, uint16_t tailHeight, uint16_t fillColor, uint16_t borderColor, uint8_t thickness) {
    Kitchen_DrawBubbleTailHelper(x - thickness + 1, y, tailWidth + thickness * 2, tailHeight + thickness * 2, borderColor);
    Kitchen_DrawBubbleTailHelper(x, y, tailWidth, tailHeight, fillColor);
}

/****************************************************************************
 Function
  KitchenDisplay_DrawCheckeredBorder

 Description
  Draw a checkerboard pattern on the top and bottom of the display
****************************************************************************/
static void KitchenDisplay_DrawCheckeredBorder(void) {
    for (uint16_t col = 0; col < KITCHEN_WIDTH; col += BORDER_SQUARE_SIZE) {
        for (uint16_t row = 0; row < 2; row++) {
            uint16_t y = KITCHEN_HEIGHT - (2 - row) * BORDER_SQUARE_SIZE;

            // alternate colors
            if (((col / BORDER_SQUARE_SIZE) + row) % 2 == 0) {
                LCD_FillRectangle(LCD_KITCHEN, col, row * BORDER_SQUARE_SIZE, col + BORDER_SQUARE_SIZE - 1, (row + 1) * BORDER_SQUARE_SIZE - 1, BORDER_CONTRAST);
                LCD_FillRectangle(LCD_KITCHEN, col, y, col + BORDER_SQUARE_SIZE - 1, y + BORDER_SQUARE_SIZE - 1, BORDER_CONTRAST);
            }

        }
    }

    // Horizontal lines marking the end of the border
    LCD_FillRectangle(LCD_KITCHEN, 0, 2 * BORDER_SQUARE_SIZE, KITCHEN_WIDTH - 1, 2 * BORDER_SQUARE_SIZE + 3, BORDER_CONTRAST);
    LCD_FillRectangle(LCD_KITCHEN, 0, KITCHEN_HEIGHT - 2 * BORDER_SQUARE_SIZE - 4, KITCHEN_WIDTH - 1, KITCHEN_HEIGHT - 2 * BORDER_SQUARE_SIZE - 1, BORDER_CONTRAST);
}

/****************************************************************************
 Function
  drawButton

 Description
  Draw a button
****************************************************************************/
static void drawButton(uint16_t centerX, uint16_t centerY, uint16_t radius, uint16_t buttonColor, uint16_t backgroundColor) {
    LCD_DrawCircle(LCD_KITCHEN, centerX, centerY, radius, buttonColor, true);
    LCD_DrawCircle(LCD_KITCHEN, centerX, centerY, radius - 3, backgroundColor, false);
    LCD_DrawCircle(LCD_KITCHEN, centerX, centerY, radius - 6, buttonColor, true);
}

