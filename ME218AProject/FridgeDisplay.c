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

#define FRIDGE_BG           0xE71A  // warm silver/taupe
#define FRIDGE_TILE_BG      0xFFDD  // cream
#define FRIDGE_TILE_SEL     0xF6F6  // warm selection highlight
#define FRIDGE_TILE_BOUGHT  0xBE49  // muted sage
#define FRIDGE_BORDER       0xB553  // soft brown-gray
#define FRIDGE_SELECTED     0xA306  // rust accent
#define FRIDGE_TEXT         0x49C6  // dark brown

#define TILE_WIDTH          148
#define TILE_HEIGHT         110
#define TILE_LEFT           8
#define TILE_TOP            8
#define TILE_STEP_X         156
#define TILE_STEP_Y         118
#define TILE_ICON_SIZE      64
#define QUANTITY_LENGTH     15

#define FRIDGE_NUM_INGREDIENTS 8

// Module Variables

static uint8_t selectedIngredient;
static bool purchased[FRIDGE_NUM_INGREDIENTS];
static char quantities[FRIDGE_NUM_INGREDIENTS][QUANTITY_LENGTH + 1];

static const char *const IngredientNames[FRIDGE_NUM_INGREDIENTS] = {
    "Pumpkin", "Sweet Potato", "Butter", "Broccoli",
    "Turkey", "Flour", "Eggs", "Milk"
};

static const Bitmap_ID_t IngredientBitmaps[FRIDGE_NUM_INGREDIENTS] = {
    BITMAP_PUMPKIN, BITMAP_SWEET_POTATO, BITMAP_BUTTER,BITMAP_BROCCOLI,
    BITMAP_TURKEY,BITMAP_FLOUR,BITMAP_EGGS,BITMAP_MILK
};

// Private Function Prototypes
static void DrawIngredientTile(uint8_t ingredient);

// Module Functions

void FridgeDisplay_Init(void) {
    selectedIngredient = FRIDGE_PUMPKIN;

    for (uint8_t i = 0; i < FRIDGE_NUM_INGREDIENTS; i++) {
        purchased[i] = false;
        quantities[i][0] = '\0';
    }

    char text[] = "three";

    purchased[1] = true;
    strcpy(quantities[1], text);

    LCD_FillScreen(LCD_FRIDGE, FRIDGE_BG);

    for (uint8_t i = 0; i < FRIDGE_NUM_INGREDIENTS; i++) {
        DrawIngredientTile(i);
    }
}

void FridgeDisplay_SetSelection(uint8_t ingredient) {
    // test
}

void FridgeDisplay_SetPurchased(uint8_t ingredient, const char *quantityText) {
    // test
}

// Private Functions

/****************************************************************************
 Function
  DrawIngredientTile

 Description
  Draw the tiles according to the info known about it's selection and if
  it's been bought with the quantity
****************************************************************************/
static void DrawIngredientTile(uint8_t ingredient) {
    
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
    uint16_t fill = purchased[ingredient] ? FRIDGE_TILE_BOUGHT : highlighted ? FRIDGE_TILE_SEL : FRIDGE_TILE_BG;
    uint16_t outline = highlighted ? FRIDGE_SELECTED : FRIDGE_BORDER;

    // Draw the entire tile, starting with outline then fill
    LCD_FillRectangle(LCD_FRIDGE, x0, y0, x1, y1, outline);
    LCD_FillRectangle(LCD_FRIDGE, x0 + 3, y0 + 3, x1 - 3, y1 - 3, fill);

    // Draw the appropriate ingredient bitmap with the background as the fill color
    LCD_DrawBitmap(LCD_FRIDGE, x0 + (TILE_WIDTH - TILE_ICON_SIZE)/2, y0 + 4, Bitmap_Get(IngredientBitmaps[ingredient]), fill);

    // Draw the ingredient label
    LCD_DrawText(LCD_FRIDGE, x0 + 4, y0 + 69, x1 - 4, y0 + 86, "IngredientNames[ingredient]", FRIDGE_TEXT, fill, 1, LCD_ALIGN_CENTER);

    // if the ingredient was bought, display the quantity bought
    if (purchased[ingredient]) { 
        LCD_DrawText(LCD_FRIDGE, x0 + 4, y0 + 89, x1 - 4, y0 + 106, quantities[ingredient], FRIDGE_TEXT, fill, 1, LCD_ALIGN_CENTER);
    }
}
