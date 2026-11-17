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

void FridgeDisplay_Init(void);

void FridgeDisplay_SetSelection(uint8_t ingredient);

void FridgeDisplay_SetPurchased(uint8_t ingredient, const char *quantityText);

#endif /* FRIDGEDISPLAY_H */