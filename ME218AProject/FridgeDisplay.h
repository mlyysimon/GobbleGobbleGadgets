/* 
 * File:   FridgeDisplay.h
 * Author: Michelle
 *
 * Created on November 16, 2026
 */

#ifndef FRIDGEDISPLAY_H
#define FRIDGEDISPLAY_H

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
void FridgeDisplay_Init(void);

/****************************************************************************
 Function
  FridgeDisplay_SetSelection

 Description
  Track ingredient selection and redraw tiles
****************************************************************************/
void FridgeDisplay_SetSelection(uint8_t ingredient);

/****************************************************************************
 Function
  FridgeDisplay_SetPurchased

 Description
  Update an ingredient's purchased status and save the quantity
 ****************************************************************************/
void FridgeDisplay_SetPurchased(uint8_t ingredient, const char *quantityText);

/****************************************************************************
 Function
  FridgeDisplay_ShowIngredients

 Description
  Draw the ingredient selection screen using the current ingredient states
****************************************************************************/
void FridgeDisplay_ShowIngredients(void);

/****************************************************************************
 Function
  FridgeDisplay_ShowQuantity

 Description
  Quantity selection page
****************************************************************************/
void FridgeDisplay_ShowQuantity(uint8_t ingredient, const char *unit, uint8_t quantity, uint16_t barWidth);

/****************************************************************************
 Function
  FridgeDisplay_UpdateQuantity

 Description
  Quantity selection update
****************************************************************************/
void FridgeDisplay_UpdateQuantity(uint8_t quantity, uint16_t barWidth);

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

#endif /* FRIDGEDISPLAY_H */