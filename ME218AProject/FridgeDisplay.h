/* 
 * File:   FridgeDisplay.h
 * Author: Michelle
 *
 * Created on November 16, 2026
 */

#ifndef FRIDGEDISPLAY_H
#define FRIDGEDISPLAY_H

#include <stdbool.h>
#include <stdint.h>

#define QUANTITY_LENGTH 15
#define FRIDGE_NUM_INGREDIENTS 8

typedef enum {
    FRIDGE_PUMPKIN,
    FRIDGE_SWEET_POTATO,
    FRIDGE_BUTTER,
    FRIDGE_BROCCOLI,
    FRIDGE_TURKEY,
    FRIDGE_FLOUR,
    FRIDGE_EGGS,
    FRIDGE_MILK
} FridgeIngredient_t;

/****************************************************************************
 Function
  FridgeDisplay_Init

 Description
  Initial fridge display showing all ingredients with selection on top left
  and no purchased ingredients
****************************************************************************/
void FridgeDisplay_Init(const bool purchased[], const char quantities[][QUANTITY_LENGTH + 1]);

/****************************************************************************
 Function
  FridgeDisplay_SetSelection

 Description
  Track ingredient selection and redraw tiles
****************************************************************************/
void FridgeDisplay_SetSelection(uint8_t ingredient, const bool purchased[]);

/****************************************************************************
 Function
  FridgeDisplay_ShowIngredients

 Description
  Draw the ingredient selection screen using the current ingredient states
****************************************************************************/
void FridgeDisplay_ShowIngredients(const bool purchased[], const char quantities[][QUANTITY_LENGTH + 1]);

/****************************************************************************
 Function
  FridgeDisplay_ShowQuantity

 Description
  Quantity selection page
****************************************************************************/
void FridgeDisplay_ShowQuantity(uint8_t ingredient, const char *unit, uint16_t quantity, uint16_t barWidth);

/****************************************************************************
 Function
  FridgeDisplay_UpdateQuantity

 Description
  Quantity selection update
****************************************************************************/
void FridgeDisplay_UpdateQuantity(uint16_t quantity, uint16_t barWidth);

/****************************************************************************
 Function
  FridgeDisplay_ShowChoice

 Description
  Display Continue Shopping and Finish Shopping options
****************************************************************************/
void FridgeDisplay_ShowChoice(void);

/****************************************************************************
 Function
  FridgeDisplay_SetChoice

 Description
  User selects the specific choice and move to the wanted screen
 ****************************************************************************/
void FridgeDisplay_SetChoice(bool continueSelected);

/****************************************************************************
 Function
  FridgeDisplay_CloseDoor

 Description
  Clear screen and display bitmap for user to close door
****************************************************************************/
void FridgeDisplay_CloseDoor(void);

#endif /* FRIDGEDISPLAY_H */