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
    BITMAP_FRIDGE_OPEN
} Bitmap_ID_t;

const LCD_Bitmap_t *Bitmap_Get(Bitmap_ID_t bitmapID);

#endif /* BITMAP_H */