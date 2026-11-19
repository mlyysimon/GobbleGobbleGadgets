/* 
 * File:   KitchenDisplay.h
 * Author: Michelle
 *
 * Created on November 6, 2026
 */

#ifndef KITCHENDISPLAY_H
#define KITCHENDISPLAY_H

#include "BITMAP.h"
#include <stdint.h>

/****************************************************************************
 Function
  WelcomeScreen

 Description
  Welcome screen graphics
****************************************************************************/
void WelcomeScreen(void);

/****************************************************************************
 Function
  KitchenDisplay_Init

 Description
  Kitchen screen background and initial message
****************************************************************************/
void KitchenDisplay_Init(void);

/****************************************************************************
 Function
  KitchenDisplay_ShowMessage

 Description
  Writing new message on kitchen background
****************************************************************************/
void KitchenDisplay_ShowMessage(const char *message);

/****************************************************************************
 Function
  KitchenDisplay_ShowInactiveMessage

 Description
  Pick a random inactive message and display it
****************************************************************************/
void KitchenDisplay_ShowInactiveMessage(void);

/****************************************************************************
 Function
  KitchenDisplay_ShowImage

 Description
  Display an image in the middle of the kitchen speech bubble
****************************************************************************/
void KitchenDisplay_ShowImage(Bitmap_ID_t bitmap);

/****************************************************************************
 Function
  KitchenDisplay_ShowGobbleWatch

 Description
  Display the current time user has taken
****************************************************************************/
void KitchenDisplay_ShowGobbleWatch(void);

/****************************************************************************
 Function
  KitchenDisplay_UpdateGameTimer

 Description
  Update the current time user has taken
****************************************************************************/
void KitchenDisplay_UpdateGameTimer(uint32_t gameElapsedSeconds);

#endif /* KITCHENDISPLAY_H */