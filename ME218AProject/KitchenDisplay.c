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

/*----------------------------- Module Defines ----------------------------*/
#define KITCHEN_BG_COLOR 0xF52B
#define LCD_TRANSPARENT_COLOR 0xF81F
#define SPEECH_BG_COLOR 0xf652
#define SPEECH_OUTLINE 0x48c1

static bool Kitchen_DrawBubbleTailHelper(uint16_t x, uint16_t y, uint16_t tailWidth, uint16_t tailHeight, uint16_t color);
static bool Kitchen_DrawBubbleTail(uint16_t x, uint16_t y, uint16_t tailWidth, uint16_t tailHeight, uint16_t fillColor, uint16_t borderColor, 
                                uint8_t thickness);

void KitchenDisplay_Init(void) {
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

// Private

/****************************************************************************
 Function
  Kitchen_DrawBubbleTailHelper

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