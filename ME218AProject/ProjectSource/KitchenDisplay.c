/****************************************************************************
 Module
   KitchenDisplay.c

 Description
   Manages the graphics and user interface of the kitchen display.

   Draws the welcome screen, Chef Gobbles character, speech bubble,
   game instructions, and GobbleWatch timer.

   Provides functions to display messages and bitmaps, update
   elapsed game time, and display inactivity warnings.

   Uses partial screen updates to minimize unnecessary redraws.

 History
   When           Who     What/Why
   -------------- ---     --------
   11/14/26       MS      Start coding
   11/19/26       MS      Refactoring
****************************************************************************/

/*----------------------------- Include Files -----------------------------*/

// This module
#include "KitchenDisplay.h"

// Standard Libraries
#include <stdint.h>
#include <stdlib.h>   // rand()
#include <stdio.h>    // snprintf()

// Display
#include "LCD_HAL.h"
#include "BITMAP.h"

/*---------------------------- Module Defines -----------------------------*/

// Display colors (RGB565)
#define KITCHEN_BG_COLOR       0xF52Bu          // Warm orange
#define SPEECH_BG_COLOR        0xF652u          // Pale orange-peach
#define SPEECH_OUTLINE         0x48C1u          // Dark brown
#define TITLE_COLOR            0x7041u          // Dark rusty red
#define BORDER_CONTRAST        0x91C0u          // Dark orange-brown

// Display dimensions and layout
#define KITCHEN_WIDTH          480u
#define KITCHEN_HEIGHT         320u
#define BORDER_SQUARE_SIZE     10u              // Size of alternating squares in border

// Inactivity messages
#define NUM_INACTIVE_MESSAGES  5u               // Number of possible inactivity messages to choose from

// GobbleWatch warning thresholds (seconds)
#define GOBBLEWATCH_FIRST_WARNING   20u         
#define GOBBLEWATCH_SECOND_WARNING  45u
#define GOBBLEWATCH_FINAL_WARNING   60u

/*----------------------------- Module Variables ---------------------------*/
static const char * const InactiveMessages[NUM_INACTIVE_MESSAGES] = {
    "Gobble gobble! Did someone fall asleep on the job? Wake up!",
    "Hello? Anybody cooking? My feathers are turning gray over here!",
    "Someone's been slacking in my kitchen! Back to square one!",
    "No worries, young chef! Even the best cooks need a breather. Let's start fresh!",
    "Oopsie! Looks like our little chef needs a break. Come back when you're ready!"
};

static const char * const GobbleMessages[] = {
    "Time flies when you're a turkey!",
    "Tick tock, let's get moving!",
    "Somebody's moving at a snail's pace...",
    "Chef Gobbles is judging you..."
};

// Track the currently displayed GobbleWatch commentary
static uint8_t lastMessageIndex = 0;

/*----------------------- Private Function Prototypes ----------------------*/
static void Kitchen_DrawBubbleTailHelper(uint16_t x, uint16_t y, uint16_t tailWidth, uint16_t tailHeight, uint16_t color);
static void Kitchen_DrawBubbleTail(uint16_t x, uint16_t y, uint16_t tailWidth, uint16_t tailHeight, uint16_t fillColor, uint16_t borderColor, 
                                uint8_t thickness);
static void KitchenDisplay_DrawCheckeredBorder(void);

/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
   WelcomeScreen

 Description
   Draws the welcome screen displayed before the game begins.

   Clears the kitchen display and draws the checkered border,
   game title, decorative chef hat, and START instructions.

   Includes a button graphic indicating how to begin the game.
****************************************************************************/
void WelcomeScreen(void) {

    // Initialize screen background and decorative border
    LCD_FillScreen(LCD_KITCHEN, KITCHEN_BG_COLOR);
    KitchenDisplay_DrawCheckeredBorder();

    // Draw game title and decorative graphics
    LCD_DrawText(LCD_KITCHEN, 0, 40, KITCHEN_WIDTH - 1, 70, "--Welcome to--", SPEECH_OUTLINE, KITCHEN_BG_COLOR, 3, LCD_ALIGN_CENTER);
    LCD_DrawText(LCD_KITCHEN, 0, 80, KITCHEN_WIDTH - 1, 170, "Gobble Gobbles'\nKitchen", TITLE_COLOR, KITCHEN_BG_COLOR, 4, LCD_ALIGN_CENTER);
    LCD_FillRectangle(LCD_KITCHEN, 30, 180, KITCHEN_WIDTH - 30, 182, BORDER_CONTRAST);
    LCD_DrawBitmap(LCD_KITCHEN, 224, 165, Bitmap_Get(BITMAP_CHEF_HAT), KITCHEN_BG_COLOR);

    // Draw start instructions and button icon
    LCD_DrawText(LCD_KITCHEN, 0, 210, KITCHEN_WIDTH - 1, KITCHEN_HEIGHT - 2 * BORDER_SQUARE_SIZE - 5, "Press START\nto begin!", SPEECH_OUTLINE, KITCHEN_BG_COLOR, 3, LCD_ALIGN_CENTER);
    drawButton(LCD_KITCHEN, 445, 265, 15, SPEECH_OUTLINE, KITCHEN_BG_COLOR);
}

/****************************************************************************
 Function
   KitchenDisplay_Init

 Description
   Initializes the main kitchen display interface for gameplay.

   Clears the central display area while preserving the
   decorative border.

   Draws Chef Gobbles, the speech bubble, introductory
   message, and character nameplate.

   Establishes the static graphics used throughout gameplay.
****************************************************************************/
void KitchenDisplay_Init(void) {

    // Clear the gameplay area while preserving the checkered border
    LCD_FillRectangle(LCD_KITCHEN, 0, 2 * BORDER_SQUARE_SIZE + 4, KITCHEN_WIDTH - 1, KITCHEN_HEIGHT - 2 * BORDER_SQUARE_SIZE - 5, KITCHEN_BG_COLOR);

    // Draw speech bubble background, outline, and tail
    LCD_FillRectangle(LCD_KITCHEN, 25, 45, 455, 185, SPEECH_BG_COLOR);
    LCD_DrawOutlineRectangle(LCD_KITCHEN, 20, 40, 460, 190, SPEECH_OUTLINE, 5);
    Kitchen_DrawBubbleTail(115, 186, 40, 20, SPEECH_BG_COLOR, SPEECH_OUTLINE, 5);

    // Display Chef Gobbles' introduction
    LCD_DrawText(LCD_KITCHEN, 40, 60, 440, 170, "GOBBLE GOBBLE!\nOh, sorry- I'm Chef Gobbles. Who are you?", 0x0000, SPEECH_BG_COLOR, 2, LCD_ALIGN_LEFT);

    // Draw Chef Gobbles character
    LCD_DrawBitmap(LCD_KITCHEN, 30, 210, Bitmap_Get(BITMAP_CHEF_GOBBLES), KITCHEN_BG_COLOR);

    // Draw character nameplate
    LCD_FillRectangle(LCD_KITCHEN, 120, 240, 240, 280, SPEECH_OUTLINE);
    LCD_DrawText(LCD_KITCHEN, 125, 249, 235, 276, "Master Chef\nGobble Gobbles", SPEECH_BG_COLOR, SPEECH_OUTLINE, 1, LCD_ALIGN_CENTER);
}

/****************************************************************************
 Function
   KitchenDisplay_ShowMessage

 Parameters
   message: Text to display inside the speech bubble

 Description
   Displays a new message inside Chef Gobbles' speech bubble.

   Clears the previous bubble contents and draws the new text
   while preserving the speech bubble outline and tail.
****************************************************************************/
void KitchenDisplay_ShowMessage(const char *message) {

    // Clear previous speech bubble contents
    LCD_FillRectangle(LCD_KITCHEN, 25, 45, 455, 185, SPEECH_BG_COLOR);
    
    // Display new message
    LCD_DrawText(LCD_KITCHEN, 40, 60, 440, 170, message, 0x0000, SPEECH_BG_COLOR, 2, LCD_ALIGN_LEFT);
}


/****************************************************************************
 Function
   KitchenDisplay_ShowInactiveMessage

 Description
   Selects a random inactivity message from the predefined
   message list and displays it in Chef Gobbles' speech bubble.

   Uses KitchenDisplay_ShowMessage to replace the current
   speech bubble contents.
****************************************************************************/
void KitchenDisplay_ShowInactiveMessage(void) {
    uint8_t choice = rand() % NUM_INACTIVE_MESSAGES;
    KitchenDisplay_ShowMessage(InactiveMessages[choice]);
}

/****************************************************************************
 Function
   KitchenDisplay_ShowImage

 Parameters
   bitmap: Identifier of the bitmap to display

 Description
   Displays a bitmap inside Chef Gobbles' speech bubble.

   Clears the previous bubble contents and draws the selected
   bitmap at a fixed position within the speech bubble.
****************************************************************************/
void KitchenDisplay_ShowImage(Bitmap_ID_t bitmap) {
    
    // Clear previous speech bubble contents
    LCD_FillRectangle(LCD_KITCHEN, 25, 45, 455, 185, SPEECH_BG_COLOR);

    // Retrieve and draw the selected bitmap
    LCD_DrawBitmap(LCD_KITCHEN, 190, 65, Bitmap_Get(bitmap), SPEECH_BG_COLOR);
}

/****************************************************************************
 Function
   KitchenDisplay_ShowGobbleWatch

 Description
   Initializes the GobbleWatch display at the beginning
   of a new game.

   Resets message tracking, clears the GobbleWatch area,
   and displays the initial timer and commentary.
****************************************************************************/
void KitchenDisplay_ShowGobbleWatch(void) {

    // Reset message tracking for a new game
    lastMessageIndex = 0;

    // Clear the GobbleWatch area
    LCD_FillRectangle(LCD_KITCHEN, 255, 230, 460, 295, KITCHEN_BG_COLOR);

    // Draw initial timer
    LCD_DrawText(LCD_KITCHEN, 255, 230, 460, 250, "GobbleWatch: 0", SPEECH_OUTLINE, KITCHEN_BG_COLOR, 2, LCD_ALIGN_RIGHT);

    // Draw initial commentary
    LCD_DrawText(LCD_KITCHEN, 255, 265, 460, 290, GobbleMessages[0], SPEECH_OUTLINE, KITCHEN_BG_COLOR, 1, LCD_ALIGN_RIGHT);
}

/****************************************************************************
 Function
   KitchenDisplay_UpdateGameTimer

 Parameters
   elapsedSeconds: Elapsed game time in seconds

 Description
   Updates the elapsed time displayed by GobbleWatch.

   Selects the appropriate commentary message based on
   the elapsed time thresholds.

   Redraws the timer on each update and only redraws
   the commentary when its message changes.
****************************************************************************/
void KitchenDisplay_UpdateGameTimer(uint32_t elapsedSeconds) {
    char timerText[24];
    uint8_t messageIndex;

    // Convert elapsed seconds into display text
    snprintf(timerText, sizeof(timerText), "GobbleWatch: %lu", (unsigned long)elapsedSeconds);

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

    // Update commentary only when the message index changes
    if (messageIndex != lastMessageIndex) {
        LCD_FillRectangle(LCD_KITCHEN, 255, 265, 460, 290, KITCHEN_BG_COLOR);
        LCD_DrawText(LCD_KITCHEN, 255, 265, 460, 290, GobbleMessages[messageIndex], SPEECH_OUTLINE, KITCHEN_BG_COLOR, 1, LCD_ALIGN_RIGHT);
        lastMessageIndex = messageIndex;
    }
}

/*---------------------------- Private Helpers ----------------------------*/
/****************************************************************************
 Function
   Kitchen_DrawBubbleTailHelper

 Parameters
   x, y: Starting coordinates of the tail
   tailWidth: Maximum width of the tail in pixels
   tailHeight: Height of the tail in pixels
   color: RGB565 fill color

 Description
   Draws a triangular speech-bubble tail using horizontal
   rectangles that decrease in width for each successive row.

   Uses linear tapering to create the triangular shape.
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

 Parameters
   x, y: Starting coordinates of the inner tail
   tailWidth: Width of the inner tail in pixels
   tailHeight: Height of the inner tail in pixels
   fillColor: RGB565 interior color
   borderColor: RGB565 outline color
   thickness: Additional size used to create the outline

 Description
   Draws the speech-bubble tail with a colored outline.

   First draws a larger triangle using the border color,
   then overlays a smaller triangle using the fill color.
****************************************************************************/
static void Kitchen_DrawBubbleTail(uint16_t x, uint16_t y, uint16_t tailWidth, uint16_t tailHeight, uint16_t fillColor, uint16_t borderColor, uint8_t thickness) {
    Kitchen_DrawBubbleTailHelper(x - thickness + 1, y, tailWidth + thickness * 2, tailHeight + thickness * 2, borderColor);
    Kitchen_DrawBubbleTailHelper(x, y, tailWidth, tailHeight, fillColor);
}

/****************************************************************************
 Function
   KitchenDisplay_DrawCheckeredBorder

 Description
   Draws a two-row checkerboard pattern along the top
   and bottom edges of the kitchen display.

   Alternates filled squares using column and row indices,
   leaving the remaining squares in the background color.

   Adds horizontal divider lines separating the decorative
   borders from the central display area.
****************************************************************************/
static void KitchenDisplay_DrawCheckeredBorder(void) {
    for (uint16_t col = 0; col < KITCHEN_WIDTH; col += BORDER_SQUARE_SIZE) {
        for (uint16_t row = 0; row < 2; row++) {

            // Calculate the y position of the bottom row
            uint16_t y = KITCHEN_HEIGHT - (2 - row) * BORDER_SQUARE_SIZE;

            // Draw alternating squares using the contrast color
            if (((col / BORDER_SQUARE_SIZE) + row) % 2 == 0) {

                // Draw the square on the top row
                LCD_FillRectangle(LCD_KITCHEN, col, row * BORDER_SQUARE_SIZE, col + BORDER_SQUARE_SIZE - 1, (row + 1) * BORDER_SQUARE_SIZE - 1, BORDER_CONTRAST);
                
                // Draw the square on the bottom
                LCD_FillRectangle(LCD_KITCHEN, col, y, col + BORDER_SQUARE_SIZE - 1, y + BORDER_SQUARE_SIZE - 1, BORDER_CONTRAST);
            }
        }
    }

    // Draw horizontal lines marking the end of the border
    LCD_FillRectangle(LCD_KITCHEN, 0, 2 * BORDER_SQUARE_SIZE, KITCHEN_WIDTH - 1, 2 * BORDER_SQUARE_SIZE + 3, BORDER_CONTRAST);
    LCD_FillRectangle(LCD_KITCHEN, 0, KITCHEN_HEIGHT - 2 * BORDER_SQUARE_SIZE - 4, KITCHEN_WIDTH - 1, KITCHEN_HEIGHT - 2 * BORDER_SQUARE_SIZE - 1, BORDER_CONTRAST);
}

