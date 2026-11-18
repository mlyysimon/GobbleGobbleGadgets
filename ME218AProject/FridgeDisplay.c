/****************************************************************************
 Module
     FridgeDisplay.c
 Description
     Fridge graphics for ME218A Project
 History
 When           Who     What/Why
 -------------- ---     --------
  11/16/26      MS      Started Coding
*****************************************************************************/

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "LCD_HAL.h"
#include "BITMAP.h"
#include "FridgeDisplay.h"

// Module Defines

// overall fridge color palette
#define FRIDGE_BG               0xE71A  // warm silver/taupe
#define FRIDGE_TILE_BG          0xFFDD  // cream
#define FRIDGE_TILE_SEL         0xF6F6  // warm selection highlight
#define FRIDGE_TILE_BOUGHT      0xBE30  // muted sage
#define FRIDGE_BORDER           0xB553  // soft brown-gray
#define FRIDGE_BOUGHT_BORDER    0x32E7  // dark forest green
#define FRIDGE_SELECTED         0xfcc0  // rust accent
#define FRIDGE_TEXT             0x48c1  // dark brown

// fridge ingredient tiles
#define TILE_WIDTH              148
#define TILE_HEIGHT             110
#define TILE_LEFT               8
#define TILE_TOP                8
#define TILE_STEP_X             156
#define TILE_STEP_Y             118
#define TILE_ICON_SIZE          64

// Quantity screen layout
#define Q_TILE_X0               86
#define Q_TILE_Y0               75
#define Q_PANEL_X0              20
#define Q_PANEL_Y0              217
#define Q_PANEL_X1              299
#define Q_PANEL_Y1              400
#define Q_BAR_X                 45
#define Q_BAR_Y                 350
#define Q_BAR_WIDTH             230
#define Q_BAR_HEIGHT            18
#define Q_BAR_EMPTY             FRIDGE_TILE_SEL
#define Q_BAR_FILL              FRIDGE_SELECTED
#define Q_AMOUNT_TEXT           FRIDGE_SELECTED

// Continue/Finish screen layout
#define CHOICE_X0           30
#define CHOICE_X1           289
#define CHOICE_CONT_Y0      170
#define CHOICE_CONT_Y1      255
#define CHOICE_FIN_Y0       280
#define CHOICE_FIN_Y1       365

// Module Variables

static uint8_t selectedIngredient; // last highlighted selection
static bool quantityScreenVisible;
static uint16_t displayedQuantity;
static uint16_t displayedBarWidth;
static bool choiceScreenVisible;
static bool continueSelected;

static const char *const IngredientNames[FRIDGE_NUM_INGREDIENTS] = {
    "Pumpkin", "Sweet Potato", "Butter", "Broccoli",
    "Turkey", "Flour", "Eggs", "Milk"
};

static const Bitmap_ID_t IngredientBitmaps[FRIDGE_NUM_INGREDIENTS] = {
    BITMAP_PUMPKIN, BITMAP_SWEET_POTATO, BITMAP_BUTTER,BITMAP_BROCCOLI,
    BITMAP_TURKEY,BITMAP_FLOUR,BITMAP_EGGS,BITMAP_MILK
};

// Private Function Prototypes
static void DrawIngredientBorder(uint8_t ingredient, const bool purchased[]);
static void DrawIngredientTile(uint8_t ingredient, const bool purchased[], const char quantities[][QUANTITY_LENGTH + 1]);
static void DrawQuantityNumber(uint16_t quantity);
static void DrawChoiceOption(bool isContinue);
static void DrawChoiceBorder(bool isContinue);

// Module Functions
/****************************************************************************
 Function
  FridgeDisplay_Init

 Description
  Initial fridge display showing all ingredients with selection on top left
  and no purchased ingredients
****************************************************************************/
void FridgeDisplay_Init(const bool purchased[], const char quantities[][QUANTITY_LENGTH + 1]) {
    selectedIngredient = FRIDGE_PUMPKIN;
    continueSelected = false;
    quantityScreenVisible = false;
    choiceScreenVisible = false;

    FridgeDisplay_ShowIngredients(purchased, quantities);
}

/****************************************************************************
 Function
  FridgeDisplay_SetSelection

 Description
  Track ingredient selection and redraw tiles
****************************************************************************/
void FridgeDisplay_SetSelection(uint8_t ingredient, const bool purchased[]) {
    if (ingredient >= FRIDGE_NUM_INGREDIENTS || ingredient == selectedIngredient) {
        return;
    }

    // track previously selected ingredient
    uint8_t previous = selectedIngredient;

    // track currently selected ingredient
    selectedIngredient = ingredient;

    // redraw previously selected ingredient tile so it is no longer highlighted
    DrawIngredientBorder(previous, purchased);

    // redraw currently selected ingredient tile so it is highlighted
    DrawIngredientBorder(selectedIngredient, purchased);
}

/****************************************************************************
 Function
  FridgeDisplay_ShowIngredients

 Description
  Draw the ingredient selection screen using the current ingredient states
****************************************************************************/
void FridgeDisplay_ShowIngredients(const bool purchased[], const char quantities[][QUANTITY_LENGTH + 1]) {
    quantityScreenVisible = false;
    choiceScreenVisible = false;

    LCD_FillScreen(LCD_FRIDGE, FRIDGE_BG);

    for (uint8_t i = 0; i < FRIDGE_NUM_INGREDIENTS; i++) {
        DrawIngredientTile(i, purchased, quantities);
    }
}

/****************************************************************************
 Function
  FridgeDisplay_ShowQuantity

 Description
  Quantity selection page
****************************************************************************/
void FridgeDisplay_ShowQuantity(uint8_t ingredient, const char *unit, uint16_t quantity, uint16_t barWidth) {
    if (ingredient >= FRIDGE_NUM_INGREDIENTS || unit == NULL) {
        return;
    }

    quantityScreenVisible = true;
    choiceScreenVisible = false;
    displayedQuantity = UINT16_MAX; // sentiinel value that will force drawing the initial state
    displayedBarWidth = 0;

    // clear screen
    LCD_FillScreen(LCD_FRIDGE, FRIDGE_BG);

    // Draw the screen title
    LCD_DrawText(LCD_FRIDGE, 20, 30, 299, 50, "SELECT QUANTITY", FRIDGE_TEXT, FRIDGE_BG, 2, LCD_ALIGN_CENTER);

    // Draw the chosen tile in a centered position
    LCD_FillRectangle(LCD_FRIDGE, Q_TILE_X0, Q_TILE_Y0, Q_TILE_X0 + TILE_WIDTH - 1, Q_TILE_Y0 + TILE_HEIGHT - 1, FRIDGE_SELECTED);
    LCD_FillRectangle(LCD_FRIDGE, Q_TILE_X0 + 3, Q_TILE_Y0 + 3, Q_TILE_X0 + TILE_WIDTH - 4, Q_TILE_Y0 + TILE_HEIGHT - 4, FRIDGE_TILE_SEL);
    LCD_DrawBitmap(LCD_FRIDGE, Q_TILE_X0 + (TILE_WIDTH - TILE_ICON_SIZE) / 2, Q_TILE_Y0 + 10, Bitmap_Get(IngredientBitmaps[ingredient]), FRIDGE_TILE_SEL);
    LCD_DrawText(LCD_FRIDGE, Q_TILE_X0 + 4, Q_TILE_Y0 + 80, Q_TILE_X0 + TILE_WIDTH - 5, Q_TILE_Y0 + 100, IngredientNames[ingredient], FRIDGE_TEXT, FRIDGE_TILE_SEL, 1, LCD_ALIGN_CENTER);

    // Draw the quantity box and its labels.
    LCD_FillRectangle(LCD_FRIDGE, Q_PANEL_X0, Q_PANEL_Y0, Q_PANEL_X1, Q_PANEL_Y1, FRIDGE_BORDER);
    LCD_FillRectangle(LCD_FRIDGE, Q_PANEL_X0 + 3, Q_PANEL_Y0 + 3, Q_PANEL_X1 - 3, Q_PANEL_Y1 - 3, FRIDGE_TILE_BG);

    // Label for bar
    LCD_DrawText(LCD_FRIDGE, 35, 240, 284, 260, "AMOUNT", FRIDGE_TEXT, FRIDGE_TILE_BG, 2, LCD_ALIGN_CENTER);
    LCD_DrawText(LCD_FRIDGE, 35, 320, 284, 340, unit, FRIDGE_TEXT, FRIDGE_TILE_BG, 2, LCD_ALIGN_CENTER);

    // Instructions
    LCD_DrawText(LCD_FRIDGE, 30, 410, 289, 430, "HOLD JOYSTICK + PRESS BUTTON", FRIDGE_TEXT, FRIDGE_BG, 1, LCD_ALIGN_CENTER);

    // Fill the complete bar interior with empty-track color first.
    LCD_FillRectangle(LCD_FRIDGE, Q_BAR_X - 2, Q_BAR_Y - 2, Q_BAR_X + Q_BAR_WIDTH + 1, Q_BAR_Y + Q_BAR_HEIGHT + 1, FRIDGE_BORDER);
    LCD_FillRectangle(LCD_FRIDGE, Q_BAR_X, Q_BAR_Y, Q_BAR_X + Q_BAR_WIDTH - 1, Q_BAR_Y + Q_BAR_HEIGHT - 1, Q_BAR_EMPTY);

    // Draw the intial quantity (midpoint)
    FridgeDisplay_UpdateQuantity(quantity, barWidth);

    // Draw a button at the bottom of the screen to indicate which button to press
    drawButton(LCD_FRIDGE, 160, 440, 15, FRIDGE_TEXT, FRIDGE_BG);
}

/****************************************************************************
 Function
  FridgeDisplay_UpdateQuantity

 Description
  Quantity selection update
****************************************************************************/
void FridgeDisplay_UpdateQuantity(uint16_t quantity, uint16_t barWidth) {
    // check if we're on the quantity screen
    if (!quantityScreenVisible) {
        return;
    }

    // cap the amount we can fill the bar
    if (barWidth > Q_BAR_WIDTH) {
        barWidth = Q_BAR_WIDTH;
    }

    // if the quantity we're at is not what we're displaying, update it
    if (quantity != displayedQuantity) {
        displayedQuantity = quantity;
        DrawQuantityNumber(quantity);
    }

    // if we're increasing quantity, update the bar
    if (barWidth > displayedBarWidth) {
        LCD_FillRectangle(LCD_FRIDGE, Q_BAR_X + displayedBarWidth, Q_BAR_Y, Q_BAR_X + barWidth - 1, Q_BAR_Y + Q_BAR_HEIGHT - 1, Q_BAR_FILL);
    
    // if we're decreasing quantity, update the bar
    } else if (barWidth < displayedBarWidth) {
        LCD_FillRectangle(LCD_FRIDGE, Q_BAR_X + barWidth, Q_BAR_Y, Q_BAR_X + displayedBarWidth - 1, Q_BAR_Y + Q_BAR_HEIGHT - 1, Q_BAR_EMPTY);
    }

    // track the current state of the bar
    displayedBarWidth = barWidth;
}

/****************************************************************************
 Function
  FridgeDisplay_ShowChoice

 Description
  Display Continue and Finish options
****************************************************************************/
void FridgeDisplay_ShowChoice(void) {
    quantityScreenVisible = false;
    choiceScreenVisible = true;
    continueSelected = false;

    // Clear previous screen
    LCD_FillScreen(LCD_FRIDGE, FRIDGE_BG);

    // Draw screen title
    LCD_DrawText(LCD_FRIDGE, 20, 50, 299, 80, "CONFIRMED!", FRIDGE_TEXT, FRIDGE_BG, 3, LCD_ALIGN_CENTER);

    LCD_DrawText(LCD_FRIDGE, 20, 90, 299, 150, "What would you like to do now?", FRIDGE_TEXT, FRIDGE_BG, 2, LCD_ALIGN_CENTER);

    // Draw both options
    DrawChoiceOption(true);
    DrawChoiceOption(false);

    // Draw a button at the bottom of the screen to indicate which button to press
    drawButton(LCD_FRIDGE, 160, 400, 15, FRIDGE_TEXT, FRIDGE_BG);
}

/****************************************************************************
 Function
  FridgeDisplay_SetChoice

 Description
  Update highlighted option. Input true = continue, false = finish
****************************************************************************/
void FridgeDisplay_SetChoice(bool selectContinue) {

    if (!choiceScreenVisible ||
        selectContinue == continueSelected) {
        return;
    }

    // Update selection
    continueSelected = selectContinue;

    // Redraw both options
    DrawChoiceBorder(true);
    DrawChoiceBorder(false);
}

/****************************************************************************
 Function
  FridgeDisplay_CloseDoor

 Description
  Clear screen and display bitmap for user to close door
****************************************************************************/
void FridgeDisplay_CloseDoor(void) {

    // Clear screen
    LCD_FillScreen(LCD_FRIDGE, FRIDGE_BG);

    // Display fridge closed bitmap
    LCD_DrawBitmap(LCD_FRIDGE, 110, 190, Bitmap_Get(BITMAP_FRIDGE_CLOSE), FRIDGE_BG);
}

// Private Functions

/****************************************************************************
 Function
  DrawIngredientBorder

 Description
  Draws a different border color based on selection/purchased identity
****************************************************************************/
static void DrawIngredientBorder(uint8_t ingredient, const bool purchased[]) {
    // determine location of tile
    uint16_t col = ingredient % 2;
    uint16_t row = ingredient / 2;
    uint16_t x0 = TILE_LEFT + col * TILE_STEP_X;
    uint16_t y0 = TILE_TOP + row * TILE_STEP_Y;
    uint16_t x1 = x0 + TILE_WIDTH - 1;
    uint16_t y1 = y0 + TILE_HEIGHT - 1;

    // determine border color
    uint16_t outline = (ingredient == selectedIngredient) ? FRIDGE_SELECTED : purchased[ingredient] ? FRIDGE_BOUGHT_BORDER : FRIDGE_BORDER;

    // top border
    LCD_FillRectangle(LCD_FRIDGE, x0, y0, x1, y0 + 2, outline);
    // bottom border
    LCD_FillRectangle(LCD_FRIDGE, x0, y1 - 2, x1, y1, outline);
    // left border
    LCD_FillRectangle(LCD_FRIDGE, x0, y0 + 3, x0 + 2, y1 - 3, outline);
    // right border
    LCD_FillRectangle(LCD_FRIDGE, x1 - 2, y0 + 3, x1, y1 - 3, outline);
}

/****************************************************************************
 Function
  DrawIngredientTile

 Description
  Draw the tiles according to the info known about it's selection and if
  it's been bought with the quantity
****************************************************************************/
static void DrawIngredientTile(uint8_t ingredient, const bool purchased[], const char quantities[][QUANTITY_LENGTH + 1]) {
    
    // determine location of tile
    uint16_t col = ingredient % 2;
    uint16_t row = ingredient / 2;
    uint16_t x0 = TILE_LEFT + col * TILE_STEP_X;
    uint16_t y0 = TILE_TOP + row * TILE_STEP_Y;
    uint16_t x1 = x0 + TILE_WIDTH - 1;
    uint16_t y1 = y0 + TILE_HEIGHT - 1;

    // check if the ingredient is currently selected
    bool highlighted = (ingredient == selectedIngredient);

    // determine colors
    uint16_t fill = purchased[ingredient] ? FRIDGE_TILE_BOUGHT : FRIDGE_TILE_BG;
    uint16_t outline = highlighted ? FRIDGE_SELECTED : purchased[ingredient] ? FRIDGE_BOUGHT_BORDER : FRIDGE_BORDER;

    // Draw the entire tile, starting with outline then fill
    LCD_FillRectangle(LCD_FRIDGE, x0, y0, x1, y1, outline);
    LCD_FillRectangle(LCD_FRIDGE, x0 + 3, y0 + 3, x1 - 3, y1 - 3, fill);

    // Draw the appropriate ingredient bitmap with the background as the fill color
    LCD_DrawBitmap(LCD_FRIDGE, x0 + (TILE_WIDTH - TILE_ICON_SIZE)/2, y0 + 4, Bitmap_Get(IngredientBitmaps[ingredient]), fill);

    // Draw the ingredient label
    LCD_DrawText(LCD_FRIDGE, x0 + 4, y0 + 69, x1 - 4, y0 + 86, IngredientNames[ingredient], FRIDGE_TEXT, fill, 1, LCD_ALIGN_CENTER);

    // if the ingredient was bought, display the quantity bought
    if (purchased[ingredient]) { 
        LCD_DrawText(LCD_FRIDGE, x0 + 4, y0 + 89, x1 - 4, y0 + 106, quantities[ingredient], FRIDGE_TEXT, fill, 1, LCD_ALIGN_CENTER);
    }
}

/****************************************************************************
 Function
  DrawQuantityNumber

 Description
    Convert an integer to text and redraw only the large number region
****************************************************************************/
static void DrawQuantityNumber(uint16_t quantity) {
    char text[4];

    // format the number we want to display
    if (quantity >= 100) {
        text[0] = '0' + quantity / 100;
        text[1] = '0' + (quantity / 10) % 10;
        text[2] = '0' + quantity % 10;
        text[3] = '\0';
    } else if (quantity >= 10) {
        text[0] = '0' + quantity / 10;
        text[1] = '0' + quantity % 10;
        text[2] = '\0';
    } else {
        text[0] = '0' + quantity;
        text[1] = '\0';
    }

    // clear the previous number
    LCD_FillRectangle(LCD_FRIDGE, 45, 278, 274, 310, FRIDGE_TILE_BG);

    // display the new number
    LCD_DrawText(LCD_FRIDGE, 45, 278, 274, 310, text, Q_AMOUNT_TEXT, FRIDGE_TILE_BG, 3, LCD_ALIGN_CENTER);
}

/****************************************************************************
 Function
  DrawChoiceOption

 Description
  Draw one choice option based on its current selection status
****************************************************************************/
static void DrawChoiceOption(bool isContinue) {

    // determine location based on which option was selected
    uint16_t y0 = isContinue ? CHOICE_CONT_Y0 : CHOICE_FIN_Y0;
    uint16_t y1 = isContinue ? CHOICE_CONT_Y1 : CHOICE_FIN_Y1;

    // Determine whether this option is selected
    bool highlighted = (isContinue == continueSelected);

    // Determine colors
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

 Description
  Draws a different border color based on selection/purchased identity
****************************************************************************/
static void DrawChoiceBorder(bool isContinue) {
    // determine location based on which option was selected
    uint16_t y0 = isContinue ? CHOICE_CONT_Y0 : CHOICE_FIN_Y0;
    uint16_t y1 = isContinue ? CHOICE_CONT_Y1 : CHOICE_FIN_Y1;


    // determine border color
    uint16_t outline = isContinue == continueSelected ? FRIDGE_SELECTED : FRIDGE_BORDER;

    // top border
    LCD_FillRectangle(LCD_FRIDGE, CHOICE_X0, y0, CHOICE_X1, y0 + 2, outline);
    // bottom border
    LCD_FillRectangle(LCD_FRIDGE, CHOICE_X0, y1 - 2, CHOICE_X1, y1, outline);
    // left border
    LCD_FillRectangle(LCD_FRIDGE, CHOICE_X0, y0 + 3, CHOICE_X0 + 2, y1 - 3, outline);
    // right border
    LCD_FillRectangle(LCD_FRIDGE, CHOICE_X1 - 2, y0 + 3, CHOICE_X1, y1 - 3, outline);
}