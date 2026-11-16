/* 
 * File:   KitchenDisplay.h
 * Author: Michelle
 *
 * Created on November 6, 2026
 */

#ifndef KITCHENDISPLAY_H
#define KITCHENDISPLAY_H

#include "BITMAP.h"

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
  KitchenDisplay_PhaseTracker

 Description
  Display the current phase user is on.
****************************************************************************/
void KitchenDisplay_PhaseTracker(int8_t phase);

#endif /* KITCHENDISPLAY_H */