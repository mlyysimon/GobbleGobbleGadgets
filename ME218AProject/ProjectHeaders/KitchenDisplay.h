
/****************************************************************************
 Module
   KitchenDisplay.h

 Description
   Public interface for the kitchen display graphics and user interface.

   Provides functions to draw the welcome screen, initialize the
   gameplay interface, display messages and bitmaps, and update
   the GobbleWatch timer.

   KitchenDisplay manages the visual elements displayed on the
   kitchen LCD throughout the cooking game.
****************************************************************************/

#ifndef KITCHENDISPLAY_H
#define KITCHENDISPLAY_H

/*----------------------------- Include Files -----------------------------*/

#include "BITMAP.h"
#include <stdint.h>

/*------------------------- Function Prototypes ---------------------------*/
/****************************************************************************
 Function
   WelcomeScreen

 Description
   Draws the welcome screen displayed before the game begins.

   Clears the kitchen display and draws the checkered border,
   game title, decorative chef hat, and START instructions.

   Includes a button graphic indicating how to begin the game.
****************************************************************************/
void WelcomeScreen(void);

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
void KitchenDisplay_Init(void);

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
void KitchenDisplay_ShowMessage(const char *message);

/****************************************************************************
 Function
   KitchenDisplay_ShowInactiveMessage

 Description
   Selects a random inactivity message from the predefined
   message list and displays it in Chef Gobbles' speech bubble.

   Uses KitchenDisplay_ShowMessage to replace the current
   speech bubble contents.
****************************************************************************/
void KitchenDisplay_ShowInactiveMessage(void);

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
void KitchenDisplay_ShowImage(Bitmap_ID_t bitmap);

/****************************************************************************
 Function
   KitchenDisplay_ShowGobbleWatch

 Description
   Initializes the GobbleWatch display at the beginning
   of a new game.

   Resets message tracking, clears the GobbleWatch area,
   and displays the initial timer and commentary.
****************************************************************************/
void KitchenDisplay_ShowGobbleWatch(void);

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
void KitchenDisplay_UpdateGameTimer(uint32_t elapsedSeconds);

#endif /* KITCHENDISPLAY_H */