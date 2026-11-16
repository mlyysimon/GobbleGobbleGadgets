/* 
 * File:   KitchenDisplay.h
 * Author: Michelle
 *
 * Created on November 6, 2026
 */

#ifndef KITCHENDISPLAY_H
#define KITCHENDISPLAY_H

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

#endif /* KITCHENDISPLAY_H */