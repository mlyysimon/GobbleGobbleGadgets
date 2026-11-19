/* 
 * File:   BITMAP.h
 * Author: Michelle
 *
 * Created on November 12, 2026
 */

#ifndef BITMAP_H
#define	BITMAP_H

#include "LCD_HAL.h"

typedef enum {
    BITMAP_CHEF_GOBBLES,
    BITMAP_CHEF_HAT,
    BITMAP_FRIDGE_OPEN,
    BITMAP_FRIDGE_CLOSE,
    BITMAP_MIXER,
    BITMAP_OVEN,
    BITMAP_PUMPKIN,
    BITMAP_BUTTER,
    BITMAP_MILK,
    BITMAP_FLOUR,
    BITMAP_EGGS,
    BITMAP_SWEET_POTATO,
    BITMAP_TURKEY,
    BITMAP_BROCCOLI
} Bitmap_ID_t;

const LCD_Bitmap_t *Bitmap_Get(Bitmap_ID_t bitmapID);

#endif /* BITMAP_H */