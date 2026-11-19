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
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>    // uint8_t, uint16_t, etc.
#include "LCD_HAL.h"
#include "BITMAP.h"
#include "KitchenDisplay.h"

/*----------------------------- Module Defines ----------------------------*/
#define KITCHEN_BG_COLOR 0xF52B
#define SPEECH_BG_COLOR 0xf652
#define SPEECH_OUTLINE 0x48c1
#define TITLE_COLOR 0x7041
#define BORDER_CONTRAST 0x91c0
#define BORDER_SQUARE_SIZE 10
#define KITCHEN_WIDTH 480
#define KITCHEN_HEIGHT 320

#define NUM_INACTIVE_MESSAGES 5
#define NUM_PHASES 5

#define GOBBLEWATCH_FIRST_WARNING 20u
#define GOBBLEWATCH_SECOND_WARNING 45u
#define GOBBLEWATCH_FINAL_WARNING 60u

#define GOBBLE_X1  240
#define GOBBLE_Y1  245
#define GOBBLE_X2  455
#define GOBBLE_Y2  300

/*----------------------------- Module Variables ---------------------------*/
static const char *InactiveMessages[NUM_INACTIVE_MESSAGES] = {
    "Gobble gobble! Did someone fall asleep on the job? Wake up!",
    "Hello? Anybody cooking? My feathers are turning gray over here!",
    "Someone's been slacking in my kitchen! Back to square one!",
    "No worries, young chef! Even the best cooks need a breather. Let's start fresh!",
    "Oopsie! Looks like our little chef needs a break. Come back when you're ready!"
};

static const char *GobbleMessages[] = {
    "Time flies when you're a turkey!",
    "Tick tock, let's get moving!",
    "Somebody's moving at a snail's pace...",
    "Chef Gobbles is judging you..."
};

static uint8_t lastMessageIndex = 0;

/*--------------------------- Function Prototypes --------------------------*/
static void Kitchen_DrawBubbleTailHelper(uint16_t x, uint16_t y, uint16_t tailWidth, uint16_t tailHeight, uint16_t color);
static void Kitchen_DrawBubbleTail(uint16_t x, uint16_t y, uint16_t tailWidth, uint16_t tailHeight, uint16_t fillColor, uint16_t borderColor, 
                                uint8_t thickness);
static void KitchenDisplay_DrawCheckeredBorder(void);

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
    LCD_DrawText(LCD_KITCHEN, 0, 40, KITCHEN_WIDTH - 1, 70, "--Welcome to--", SPEECH_OUTLINE, KITCHEN_BG_COLOR, 3, LCD_ALIGN_CENTER);
    LCD_DrawText(LCD_KITCHEN, 0, 80, KITCHEN_WIDTH - 1, 170, "Gobble Gobbles'\nKitchen", TITLE_COLOR, KITCHEN_BG_COLOR, 4, LCD_ALIGN_CENTER);
    LCD_FillRectangle(LCD_KITCHEN, 30, 180, KITCHEN_WIDTH - 30, 182, BORDER_CONTRAST);
    LCD_DrawBitmap(LCD_KITCHEN, 224, 165, Bitmap_Get(BITMAP_CHEF_HAT), KITCHEN_BG_COLOR);
    LCD_DrawText(LCD_KITCHEN, 0, 210, KITCHEN_WIDTH - 1, KITCHEN_HEIGHT - 2 * BORDER_SQUARE_SIZE - 5, "Press START\nto begin!", SPEECH_OUTLINE, KITCHEN_BG_COLOR, 3, LCD_ALIGN_CENTER);
    drawButton(LCD_KITCHEN, 445, 265, 15, SPEECH_OUTLINE, KITCHEN_BG_COLOR);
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
    LCD_DrawText(LCD_KITCHEN, 40, 60, 440, 170, "GOBBLE GOBBLE!\nOh, sorry- I'm Chef Gobbles. Who are you?", 0x0000, SPEECH_BG_COLOR, 2, LCD_ALIGN_LEFT);

    // Draw the turkey
    LCD_DrawBitmap(LCD_KITCHEN, 30, 210, Bitmap_Get(BITMAP_CHEF_GOBBLES), KITCHEN_BG_COLOR);

    // Create nameplate
    LCD_FillRectangle(LCD_KITCHEN, 120, 240, 240, 280, SPEECH_OUTLINE);
    LCD_DrawText(LCD_KITCHEN, 125, 249, 235, 276, "Master Chef\nGobble Gobbles", SPEECH_BG_COLOR, SPEECH_OUTLINE, 1, LCD_ALIGN_CENTER);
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
    LCD_DrawText(LCD_KITCHEN, 40, 60, 440, 170, message, 0x0000, SPEECH_BG_COLOR, 2, LCD_ALIGN_LEFT);
}

/****************************************************************************
 Function
  KitchenDisplay_ShowInactiveMessage

 Description
  Pick a random inactive message and display it
****************************************************************************/
void KitchenDisplay_ShowInactiveMessage(void) {
    uint8_t choice = rand() % NUM_INACTIVE_MESSAGES;

    KitchenDisplay_ShowMessage(InactiveMessages[choice]);
}

/****************************************************************************
 Function
  KitchenDisplay_ShowImage

 Description
  Display an image in the middle of the kitchen speech bubble
****************************************************************************/
void KitchenDisplay_ShowImage(Bitmap_ID_t bitmap) {
    // clear out speech bubble
    LCD_FillRectangle(LCD_KITCHEN, 25, 45, 455, 185, SPEECH_BG_COLOR);

    // draw the bitmap
    LCD_DrawBitmap(LCD_KITCHEN, 190, 65, Bitmap_Get(bitmap), SPEECH_BG_COLOR);
}

/****************************************************************************
 Function
  KitchenDisplay_ShowGobbleWatch

 Description
  Initializes GobbleWatch with zero elapsed time and the first message.
****************************************************************************/
void KitchenDisplay_ShowGobbleWatch(void) {

    // Reset message tracking for a new game
    lastMessageIndex = 0;

    // Clear the GobbleWatch area
    LCD_FillRectangle(LCD_KITCHEN, 255, 230, 460, 295,
                      KITCHEN_BG_COLOR);

    // Draw initial timer
    LCD_DrawText(LCD_KITCHEN, 255, 230, 460, 250,
                 "GobbleWatch: 0",
                 SPEECH_OUTLINE, KITCHEN_BG_COLOR,
                 2, LCD_ALIGN_RIGHT);

    // Draw initial commentary
    LCD_DrawText(LCD_KITCHEN, 255, 265, 460, 290,
                 GobbleMessages[0],
                 SPEECH_OUTLINE, KITCHEN_BG_COLOR,
                 1, LCD_ALIGN_RIGHT);
}

/****************************************************************************
 Function
  KitchenDisplay_UpdateGameTimer

 Description
  Updates the elapsed time and changes the GobbleWatch message
  at 15, 30, and 45 seconds.
****************************************************************************/
void KitchenDisplay_UpdateGameTimer(uint32_t elapsedSeconds) {

    char timerText[32];
    uint8_t messageIndex;

    // Convert elapsed seconds into display text
    snprintf(timerText, sizeof(timerText),
             "GobbleWatch: %lu",
             (unsigned long)elapsedSeconds);

    // Determine which message to display
    if (elapsedSeconds < GOBBLEWATCH_FIRST_WARNING) {
        messageIndex = 0;
    } else if (elapsedSeconds < GOBBLEWATCH_SECOND_WARNING) {
        messageIndex = 1;
    } else if (elapsedSeconds < GOBBLEWATCH_FINAL_WARNING) {
        messageIndex = 2;
    } else {
        messageIndex = 3;
    }

    // Clear and redraw the timer only
    LCD_FillRectangle(LCD_KITCHEN, 255, 230, 460, 250, KITCHEN_BG_COLOR);

    LCD_DrawText(LCD_KITCHEN, 255, 230, 460, 250, timerText, SPEECH_OUTLINE, KITCHEN_BG_COLOR, 2, LCD_ALIGN_RIGHT);

    // Update commentary only when the message changes
    if (messageIndex != lastMessageIndex) {

        LCD_FillRectangle(LCD_KITCHEN, 255, 265, 460, 290, KITCHEN_BG_COLOR);

        LCD_DrawText(LCD_KITCHEN, 255, 265, 460, 290,
                     GobbleMessages[messageIndex],
                     SPEECH_OUTLINE, KITCHEN_BG_COLOR,
                     1, LCD_ALIGN_RIGHT);

        lastMessageIndex = messageIndex;
    }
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

