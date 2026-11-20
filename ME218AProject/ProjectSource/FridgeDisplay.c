/****************************************************************************
 Module
   FridgeDisplay.c

 Description
   Manages the graphics and user interface of the fridge display.

   Draws the ingredient selection grid, quantity adjustment screen,
   Continue/Finish menu, and fridge closure instructions.

   Tracks the displayed ingredient selection, quantity, and menu
   state to minimize unnecessary screen redraws.

   Uses partial updates for selection borders and quantity changes
   while performing full-screen redraws when switching screens.

 History
   When           Who     What/Why
   -------------- ---     --------
   11/16/26       MS      Started Coding
   11/19/26       MS      Refactoring
****************************************************************************/

/*----------------------------- Include Files -----------------------------*/

// This module
#include "FridgeDisplay.h"

// Standard Libraries
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>     // NULL
#include <stdio.h>      // snprintf()

// Display
#include "LCD_HAL.h"
#include "BITMAP.h"

/*---------------------------- Module Defines -----------------------------*/

// Fridge display colors (RGB565)
#define FRIDGE_BG               0xE71Au  // Warm silver/taupe
#define FRIDGE_TILE_BG          0xFFDDu  // Cream
#define FRIDGE_TILE_SEL         0xF6F6u  // Warm selection highlight
#define FRIDGE_TILE_BOUGHT      0xBE30u  // Muted sage
#define FRIDGE_BORDER           0xB553u  // Soft brown-gray
#define FRIDGE_BOUGHT_BORDER    0x32E7u  // Dark forest green
#define FRIDGE_SELECTED         0xFCC0u  // Bright orange
#define FRIDGE_TEXT             0x48C1u  // Dark brown

// Ingredient grid layout (pixels)
#define TILE_WIDTH              148u
#define TILE_HEIGHT             110u
#define TILE_LEFT               8u
#define TILE_TOP                8u
#define TILE_STEP_X             156u
#define TILE_STEP_Y             118u
#define TILE_ICON_SIZE          64u

// Quantity selection screen layout (pixels)
#define Q_TILE_X0               86u
#define Q_TILE_Y0               75u
#define Q_PANEL_X0              20u
#define Q_PANEL_Y0              217u
#define Q_PANEL_X1              299u
#define Q_PANEL_Y1              400u
#define Q_BAR_X                 45u
#define Q_BAR_Y                 350u
#define Q_BAR_WIDTH             230u
#define Q_BAR_HEIGHT            18u

// Quantity display colors
#define Q_BAR_EMPTY             FRIDGE_TILE_SEL
#define Q_BAR_FILL              FRIDGE_SELECTED
#define Q_AMOUNT_TEXT           FRIDGE_SELECTED

// Continue/Finish screen layout (pixels)
#define CHOICE_X0               30u
#define CHOICE_X1               289u
#define CHOICE_CONT_Y0          170u
#define CHOICE_CONT_Y1          255u
#define CHOICE_FIN_Y0           280u
#define CHOICE_FIN_Y1           365u

/*--------------------------- Module Variables ----------------------------*/

// Ingredient selection
static uint8_t selectedIngredient;

// Quantity screen tracking
static bool quantityScreenVisible;
static uint16_t displayedQuantity;
static uint8_t displayedBarWidth;

// Continue/Finish screen tracking
static bool choiceScreenVisible;
static bool continueSelected;

// Ingredient labels and bitmaps follow the ingredient index order (0-7)
static const char *const IngredientNames[FRIDGE_NUM_INGREDIENTS] = {
    "Pumpkin", "Sweet Potato", "Butter", "Broccoli",
    "Turkey", "Flour", "Eggs", "Milk"
};

static const Bitmap_ID_t IngredientBitmaps[FRIDGE_NUM_INGREDIENTS] = {
    BITMAP_PUMPKIN, BITMAP_SWEET_POTATO, BITMAP_BUTTER, BITMAP_BROCCOLI,
    BITMAP_TURKEY, BITMAP_FLOUR, BITMAP_EGGS, BITMAP_MILK
};

/*----------------------- Private Function Prototypes ----------------------*/
static void DrawIngredientBorder(uint8_t ingredient, const bool purchased[]);
static void DrawIngredientTile(uint8_t ingredient, const bool purchased[], const char quantities[][QUANTITY_LENGTH + 1]);
static void DrawQuantityNumber(uint16_t quantity);
static void DrawChoiceOption(bool isContinue);
static void DrawChoiceBorder(bool isContinue);

/*------------------------------ Module Code ------------------------------*/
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
void FridgeDisplay_Init(const bool purchased[], const char quantities[][QUANTITY_LENGTH + 1]) {
    selectedIngredient = 0;
    continueSelected = false;
    quantityScreenVisible = false;
    choiceScreenVisible = false;

    FridgeDisplay_ShowIngredients(purchased, quantities);
}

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
void FridgeDisplay_SetSelection(uint8_t ingredient, const bool purchased[]) {
    if (ingredient >= FRIDGE_NUM_INGREDIENTS || ingredient == selectedIngredient) {
        return;
    }

    // Save previous selection before updating the current selected ingredient
    uint8_t previous = selectedIngredient;
    selectedIngredient = ingredient;

    // Restore previous tile border and highlight the newly selected tile
    DrawIngredientBorder(previous, purchased);
    DrawIngredientBorder(selectedIngredient, purchased);
}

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
void FridgeDisplay_ShowIngredients(const bool purchased[], const char quantities[][QUANTITY_LENGTH + 1]) {
    quantityScreenVisible = false;
    choiceScreenVisible = false;

    LCD_FillScreen(LCD_FRIDGE, FRIDGE_BG);

    // Draw all ingredient tiles using their current purchase states
    for (uint8_t i = 0; i < FRIDGE_NUM_INGREDIENTS; i++) {
        DrawIngredientTile(i, purchased, quantities);
    }
}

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
void FridgeDisplay_ShowQuantity(uint8_t ingredient, const char *unit, uint16_t quantity, uint16_t barWidth) {
    if (ingredient >= FRIDGE_NUM_INGREDIENTS || unit == NULL) {
        return;
    }

    quantityScreenVisible = true;
    choiceScreenVisible = false;
    displayedQuantity = UINT16_MAX;     // Sentinel value that forces initial quantity to be drawn
    displayedBarWidth = 0;              // Start with an empty quantity bar

    // Clear the screen
    LCD_FillScreen(LCD_FRIDGE, FRIDGE_BG);

    // Draw the "Select Quantity" title
    LCD_DrawText(LCD_FRIDGE, 20, 30, 299, 50, "SELECT QUANTITY", FRIDGE_TEXT, FRIDGE_BG, 2, LCD_ALIGN_CENTER);

    // Draw the selected ingredient tile in the center of the upper half of the screen
    LCD_FillRectangle(LCD_FRIDGE, Q_TILE_X0, Q_TILE_Y0, Q_TILE_X0 + TILE_WIDTH - 1, Q_TILE_Y0 + TILE_HEIGHT - 1, FRIDGE_SELECTED);
    LCD_FillRectangle(LCD_FRIDGE, Q_TILE_X0 + 3, Q_TILE_Y0 + 3, Q_TILE_X0 + TILE_WIDTH - 4, Q_TILE_Y0 + TILE_HEIGHT - 4, FRIDGE_TILE_SEL);
    LCD_DrawBitmap(LCD_FRIDGE, Q_TILE_X0 + (TILE_WIDTH - TILE_ICON_SIZE) / 2, Q_TILE_Y0 + 10, Bitmap_Get(IngredientBitmaps[ingredient]), FRIDGE_TILE_SEL);
    LCD_DrawText(LCD_FRIDGE, Q_TILE_X0 + 4, Q_TILE_Y0 + 80, Q_TILE_X0 + TILE_WIDTH - 5, Q_TILE_Y0 + 100, IngredientNames[ingredient], FRIDGE_TEXT, FRIDGE_TILE_SEL, 1, LCD_ALIGN_CENTER);

    // Draw the quantity box
    LCD_FillRectangle(LCD_FRIDGE, Q_PANEL_X0, Q_PANEL_Y0, Q_PANEL_X1, Q_PANEL_Y1, FRIDGE_BORDER);
    LCD_FillRectangle(LCD_FRIDGE, Q_PANEL_X0 + 3, Q_PANEL_Y0 + 3, Q_PANEL_X1 - 3, Q_PANEL_Y1 - 3, FRIDGE_TILE_BG);

    // Draw the quantity labels and units
    LCD_DrawText(LCD_FRIDGE, 35, 240, 284, 260, "AMOUNT", FRIDGE_TEXT, FRIDGE_TILE_BG, 2, LCD_ALIGN_CENTER);
    LCD_DrawText(LCD_FRIDGE, 35, 320, 284, 340, unit, FRIDGE_TEXT, FRIDGE_TILE_BG, 2, LCD_ALIGN_CENTER);

    // Draw the instructions
    LCD_DrawText(LCD_FRIDGE, 30, 410, 289, 430, "HOLD JOYSTICK + PRESS BUTTON", FRIDGE_TEXT, FRIDGE_BG, 1, LCD_ALIGN_CENTER);

    // Draw the quantity bar
    LCD_FillRectangle(LCD_FRIDGE, Q_BAR_X - 2, Q_BAR_Y - 2, Q_BAR_X + Q_BAR_WIDTH + 1, Q_BAR_Y + Q_BAR_HEIGHT + 1, FRIDGE_BORDER);
    LCD_FillRectangle(LCD_FRIDGE, Q_BAR_X, Q_BAR_Y, Q_BAR_X + Q_BAR_WIDTH - 1, Q_BAR_Y + Q_BAR_HEIGHT - 1, Q_BAR_EMPTY);

    // Draw the initial quantity and bar fill
    FridgeDisplay_UpdateQuantity(quantity, barWidth);

    // Draw a button at the bottom of the screen to indicate which button to press
    drawButton(LCD_FRIDGE, 160, 440, 15, FRIDGE_TEXT, FRIDGE_BG);
}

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
void FridgeDisplay_UpdateQuantity(uint16_t quantity, uint16_t barWidth) {
    if (!quantityScreenVisible) {
        return;
    }

    // Cap the amount we can fill the bar
    if (barWidth > Q_BAR_WIDTH) {
        barWidth = Q_BAR_WIDTH;
    }

    // If the current quantity is not being displayed, update
    if (quantity != displayedQuantity) {
        displayedQuantity = quantity;
        DrawQuantityNumber(quantity);
    }

    // If bar width is being increased, draw fill pixels corresponding to the amount of increase
    if (barWidth > displayedBarWidth) {
        LCD_FillRectangle(LCD_FRIDGE, Q_BAR_X + displayedBarWidth, Q_BAR_Y, Q_BAR_X + barWidth - 1, Q_BAR_Y + Q_BAR_HEIGHT - 1, Q_BAR_FILL);
    
    // If the bar width is decreasing, clear only the portion of the bar that is no longer filled
    } else if (barWidth < displayedBarWidth) {
        LCD_FillRectangle(LCD_FRIDGE, Q_BAR_X + barWidth, Q_BAR_Y, Q_BAR_X + displayedBarWidth - 1, Q_BAR_Y + Q_BAR_HEIGHT - 1, Q_BAR_EMPTY);
    }

    // Store the current amount of pixels filling the bar
    displayedBarWidth = barWidth;
}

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
void FridgeDisplay_ShowChoice(void) {
    quantityScreenVisible = false;
    choiceScreenVisible = true;

    // Initialize choice screen state with Finish selected
    continueSelected = false;

    // Clear previous screen and draw confirmation messages
    LCD_FillScreen(LCD_FRIDGE, FRIDGE_BG);
    LCD_DrawText(LCD_FRIDGE, 20, 50, 299, 80, "CONFIRMED!", FRIDGE_TEXT, FRIDGE_BG, 3, LCD_ALIGN_CENTER);
    LCD_DrawText(LCD_FRIDGE, 20, 90, 299, 150, "What would you like to do now?", FRIDGE_TEXT, FRIDGE_BG, 2, LCD_ALIGN_CENTER);

    // Draw Continue and Finish options
    DrawChoiceOption(true);
    DrawChoiceOption(false);

    // Draw confirmation button graphic
    drawButton(LCD_FRIDGE, 160, 400, 15, FRIDGE_TEXT, FRIDGE_BG);
}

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
void FridgeDisplay_SetChoice(bool selectContinue) {
    if (!choiceScreenVisible || selectContinue == continueSelected) {
        return;
    }

    // Update the selected option
    continueSelected = selectContinue;

    // Redraw option borders to reflect the updated selection
    DrawChoiceBorder(true);
    DrawChoiceBorder(false);
}

/****************************************************************************
 Function
   FridgeDisplay_CloseDoor

 Description
   Displays the fridge closure instructions after ingredient
   selection is complete.

   Clears the fridge display and draws the fridge closure
   bitmap to prompt the player to close the fridge door.
****************************************************************************/
void FridgeDisplay_CloseDoor(void) {
    
    // Clear previous screen tracking
    quantityScreenVisible = false;
    choiceScreenVisible = false;

    // Clear screen and display fridge closure icon
    LCD_FillScreen(LCD_FRIDGE, FRIDGE_BG);
    LCD_DrawBitmap(LCD_FRIDGE, 110, 190, Bitmap_Get(BITMAP_FRIDGE_CLOSE), FRIDGE_BG);
}

/*---------------------------- Private Helpers ----------------------------*/
/****************************************************************************
 Function
   DrawIngredientBorder

 Parameters
   ingredient: Index of the ingredient tile to update
   purchased: Array indicating which ingredients have been purchased

 Description
   Redraws the border of an ingredient tile based on its
   current selection and purchase status.

   Calculates the tile coordinates from its ingredient index
   and updates only the four border edges.

   Uses the selection color for highlighted tiles, the
   purchased color for unselected purchased tiles, and
   the default border color otherwise.
****************************************************************************/
static void DrawIngredientBorder(uint8_t ingredient, const bool purchased[]) {
    
    // Determine location of ingredient tile
    uint16_t col = ingredient % 2;
    uint16_t row = ingredient / 2;
    uint16_t x0 = TILE_LEFT + col * TILE_STEP_X;
    uint16_t y0 = TILE_TOP + row * TILE_STEP_Y;
    uint16_t x1 = x0 + TILE_WIDTH - 1;
    uint16_t y1 = y0 + TILE_HEIGHT - 1;

    // Determine the border color based on selected ingredient or purchased status
    uint16_t outline = (ingredient == selectedIngredient) ? FRIDGE_SELECTED : purchased[ingredient] ? FRIDGE_BOUGHT_BORDER : FRIDGE_BORDER;

    // Draw the border from top -> bottom -> left -> right
    LCD_FillRectangle(LCD_FRIDGE, x0, y0, x1, y0 + 2, outline);
    LCD_FillRectangle(LCD_FRIDGE, x0, y1 - 2, x1, y1, outline);
    LCD_FillRectangle(LCD_FRIDGE, x0, y0 + 3, x0 + 2, y1 - 3, outline);
    LCD_FillRectangle(LCD_FRIDGE, x1 - 2, y0 + 3, x1, y1 - 3, outline);
}

/****************************************************************************
 Function
   DrawIngredientTile

 Parameters
   ingredient: Index of the ingredient tile to draw
   purchased: Array indicating which ingredients have been purchased
   quantities: Array containing purchased quantity strings

 Description
   Draws an ingredient tile in the selection grid.

   Calculates the tile position from its ingredient index
   and determines the appropriate background and border
   colors based on selection and purchase status.

   Draws the ingredient bitmap and name, and displays
   its purchased quantity when applicable.
****************************************************************************/
static void DrawIngredientTile(uint8_t ingredient, const bool purchased[], const char quantities[][QUANTITY_LENGTH + 1]) {
    
    // Determine location of ingredient tile
    uint16_t col = ingredient % 2;
    uint16_t row = ingredient / 2;
    uint16_t x0 = TILE_LEFT + col * TILE_STEP_X;
    uint16_t y0 = TILE_TOP + row * TILE_STEP_Y;
    uint16_t x1 = x0 + TILE_WIDTH - 1;
    uint16_t y1 = y0 + TILE_HEIGHT - 1;

    // Check if the ingredient is currently selected
    bool highlighted = (ingredient == selectedIngredient);

    // Determine tile fill and border based on selection and purchase status
    uint16_t fill = purchased[ingredient] ? FRIDGE_TILE_BOUGHT : FRIDGE_TILE_BG;
    uint16_t outline = highlighted ? FRIDGE_SELECTED : purchased[ingredient] ? FRIDGE_BOUGHT_BORDER : FRIDGE_BORDER;

    // Draw tile background and border
    LCD_FillRectangle(LCD_FRIDGE, x0, y0, x1, y1, outline);
    LCD_FillRectangle(LCD_FRIDGE, x0 + 3, y0 + 3, x1 - 3, y1 - 3, fill);

    // Draw ingredient bitmap and label
    LCD_DrawBitmap(LCD_FRIDGE, x0 + (TILE_WIDTH - TILE_ICON_SIZE)/2, y0 + 4, Bitmap_Get(IngredientBitmaps[ingredient]), fill);
    LCD_DrawText(LCD_FRIDGE, x0 + 4, y0 + 69, x1 - 4, y0 + 86, IngredientNames[ingredient], FRIDGE_TEXT, fill, 1, LCD_ALIGN_CENTER);

    // Display purchased quantity, if applicable
    if (purchased[ingredient]) { 
        LCD_DrawText(LCD_FRIDGE, x0 + 4, y0 + 89, x1 - 4, y0 + 106, quantities[ingredient], FRIDGE_TEXT, fill, 1, LCD_ALIGN_CENTER);
    }
}

/****************************************************************************
 Function
   DrawQuantityNumber

 Parameters
   quantity: Quantity value to display

 Description
   Converts the quantity to decimal text and updates the
   large quantity number on the adjustment screen.

   Clears only the quantity text region before drawing
   the updated value.
****************************************************************************/
static void DrawQuantityNumber(uint16_t quantity) {
    char text[6];   // Five digits plus null terminator

    // Convert the quantity to a decimal string
    snprintf(text, sizeof(text), "%u", (unsigned int)quantity);

    // Clear the previous quantity
    LCD_FillRectangle(LCD_FRIDGE, 45, 278, 274, 310, FRIDGE_TILE_BG);

    // Draw the updated quantity
    LCD_DrawText(LCD_FRIDGE, 45, 278, 274, 310, text, Q_AMOUNT_TEXT, FRIDGE_TILE_BG, 3, LCD_ALIGN_CENTER);
}

/****************************************************************************
 Function
   DrawChoiceOption

 Parameters
   isContinue: True for Continue, false for Finish

 Description
   Draws one option on the ingredient confirmation screen.

   Determines the option's position and selection status,
   then draws its background, border, and text.

   Highlights the currently selected option using the
   fridge selection color.
****************************************************************************/
static void DrawChoiceOption(bool isContinue) {

    // Determine location based on which option was selected
    uint16_t y0 = isContinue ? CHOICE_CONT_Y0 : CHOICE_FIN_Y0;
    uint16_t y1 = isContinue ? CHOICE_CONT_Y1 : CHOICE_FIN_Y1;

    // Determine whether this option is selected
    bool highlighted = (isContinue == continueSelected);

    // Determine colors based on selection status
    uint16_t fill = FRIDGE_TILE_BG;
    uint16_t outline = highlighted ? FRIDGE_SELECTED : FRIDGE_BORDER;

    // Draw the option with a 3-pixel border
    LCD_FillRectangle(LCD_FRIDGE, CHOICE_X0, y0, CHOICE_X1, y1, outline);
    LCD_FillRectangle(LCD_FRIDGE, CHOICE_X0 + 3, y0 + 3, CHOICE_X1 - 3, y1 - 3, fill);

    // Draw option text
    const char *title = isContinue ? "CONTINUE" : "FINISH";
    LCD_DrawText(LCD_FRIDGE, CHOICE_X0 + 5, y0 + 30, CHOICE_X1 - 5, y0 + 50, title, FRIDGE_TEXT, fill, 2, LCD_ALIGN_CENTER);
    LCD_DrawText(LCD_FRIDGE, CHOICE_X0 + 5, y0 + 55, CHOICE_X1 - 5, y0 + 70, "Ingredients", FRIDGE_TEXT, fill, 1, LCD_ALIGN_CENTER);
}

/****************************************************************************
 Function
   DrawChoiceBorder

 Parameters
   isContinue: True for Continue, false for Finish

 Description
   Updates the border of a Continue or Finish option.

   Determines the option's position and whether it is
   currently selected.

   Redraws only the four border edges, preserving the
   option background and text to minimize LCD updates.
****************************************************************************/
static void DrawChoiceBorder(bool isContinue) {

    // Determine location based on which option was selected
    uint16_t y0 = isContinue ? CHOICE_CONT_Y0 : CHOICE_FIN_Y0;
    uint16_t y1 = isContinue ? CHOICE_CONT_Y1 : CHOICE_FIN_Y1;

    // Determine the border color based on selection status
    uint16_t outline = isContinue == continueSelected ? FRIDGE_SELECTED : FRIDGE_BORDER;

    // Draw the border from top -> bottom -> left -> right
    LCD_FillRectangle(LCD_FRIDGE, CHOICE_X0, y0, CHOICE_X1, y0 + 2, outline);
    LCD_FillRectangle(LCD_FRIDGE, CHOICE_X0, y1 - 2, CHOICE_X1, y1, outline);
    LCD_FillRectangle(LCD_FRIDGE, CHOICE_X0, y0 + 3, CHOICE_X0 + 2, y1 - 3, outline);
    LCD_FillRectangle(LCD_FRIDGE, CHOICE_X1 - 2, y0 + 3, CHOICE_X1, y1 - 3, outline);
}