
/****************************************************************************
 Module
   FridgeDisplay.h

 Description
   Public interface for the fridge display graphics and user interface.

   Provides functions to draw the ingredient selection grid,
   quantity adjustment screen, Continue/Finish menu, and
   fridge closure instructions.

   FridgeDisplay manages the visual elements displayed on the
   fridge LCD throughout the fridge phase.
****************************************************************************/

#ifndef FRIDGEDISPLAY_H
#define FRIDGEDISPLAY_H

/*----------------------------- Include Files -----------------------------*/

#include <stdbool.h>
#include <stdint.h>

/*----------------------------- Module Defines ----------------------------*/

#define QUANTITY_LENGTH         15u     // Maximum number of characters in a purchased quantity string
#define FRIDGE_NUM_INGREDIENTS  8u      // Number of ingredients available in fridge

/*------------------------- Function Prototypes ---------------------------*/
/****************************************************************************
 Function
   FridgeDisplay_Init

 Parameters
   purchased: Array indicating which ingredients have been purchased
   quantities: Array containing the purchased quantity strings

 Description
   Initializes the fridge display for a new ingredient
   selection session.

   Resets the selected ingredient to Pumpkin and clears
   the quantity and choice screen tracking flags.

   Draws the ingredient grid using the supplied purchase
   information.
****************************************************************************/
void FridgeDisplay_Init(const bool purchased[], const char quantities[][QUANTITY_LENGTH + 1]);

/****************************************************************************
 Function
   FridgeDisplay_SetSelection

 Parameters
   ingredient: Index of the newly selected ingredient
   purchased: Array indicating which ingredients have been purchased

 Description
   Updates the highlighted ingredient in the selection grid.

   Ignores invalid or unchanged selections.

   Redraws only the borders of the previously selected
   and newly selected ingredients to minimize LCD updates.

   Preserves purchased ingredient indicators.
****************************************************************************/
void FridgeDisplay_SetSelection(uint8_t ingredient, const bool purchased[]);

/****************************************************************************
 Function
   FridgeDisplay_ShowIngredients

 Parameters
   purchased: Array indicating which ingredients have been purchased
   quantities: Array containing the purchased quantity strings

 Description
   Displays the ingredient selection grid using the current
   ingredient purchase information.

   Clears the fridge display and draws all ingredient tiles
   with their icons, labels, selection borders, and purchased
   quantities.

   Resets the quantity and choice screen visibility flags.
****************************************************************************/
void FridgeDisplay_ShowIngredients(const bool purchased[], const char quantities[][QUANTITY_LENGTH + 1]);

/****************************************************************************
 Function
   FridgeDisplay_ShowQuantity

 Parameters
   ingredient: Index of the ingredient being purchased
   unit: Text describing the ingredient's quantity unit
   quantity: Initial quantity to display
   barWidth: Initial filled width of the quantity bar in pixels

 Description
   Draws the quantity selection screen for the selected ingredient.

   Displays the ingredient bitmap, name, quantity panel, unit,
   adjustment bar, and confirmation instructions.

   Initializes the quantity display tracking variables and
   draws the starting quantity using FridgeDisplay_UpdateQuantity.
****************************************************************************/
void FridgeDisplay_ShowQuantity(uint8_t ingredient, const char *unit, uint16_t quantity, uint16_t barWidth);

/****************************************************************************
 Function
   FridgeDisplay_UpdateQuantity

 Parameters
   quantity: Current quantity to display
   barWidth: Desired filled width of the quantity bar in pixels

 Description
   Updates the displayed quantity and adjustment bar.

   Ignores updates when the quantity selection screen is inactive.

   Redraws the quantity number only when its value changes.

   Updates only the changed portion of the quantity bar,
   filling or clearing pixels as the bar increases or decreases.

   Limits the filled bar width to the maximum track width.
****************************************************************************/
void FridgeDisplay_UpdateQuantity(uint16_t quantity, uint16_t barWidth);

/****************************************************************************
 Function
   FridgeDisplay_ShowChoice

 Description
   Draws the ingredient confirmation screen after a purchase.

   Clears the fridge display and shows the Continue and
   Finish Ingredients options.

   Initializes the choice screen with Finish selected and
   displays the confirmation button graphic.
****************************************************************************/
void FridgeDisplay_ShowChoice(void);

/****************************************************************************
 Function
   FridgeDisplay_SetChoice

 Parameters
   selectContinue: True to select Continue, false to select Finish

 Description
   Updates the highlighted option on the confirmation screen.

   Ignores updates when the choice screen is inactive or
   the selected option has not changed.

   Redraws only the borders of the Continue and Finish
   options to reflect the new selection.
****************************************************************************/
void FridgeDisplay_SetChoice(bool selectContinue);

/****************************************************************************
 Function
   FridgeDisplay_CloseDoor

 Description
   Displays the fridge closure instructions after ingredient
   selection is complete.

   Clears the fridge display and draws the fridge closure
   bitmap to prompt the player to close the fridge door.
****************************************************************************/
void FridgeDisplay_CloseDoor(void);

#endif /* FRIDGEDISPLAY_H */