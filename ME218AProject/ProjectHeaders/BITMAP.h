/****************************************************************************
 Module
   BITMAP.h

 Description
   Public interface for the bitmap asset library used by the
   kitchen and fridge LCD displays.

   Defines identifiers for the available bitmap images and
   provides a function to retrieve their descriptors.
****************************************************************************/

#ifndef BITMAP_H
#define	BITMAP_H

/*----------------------------- Include Files -----------------------------*/
#include "LCD_HAL.h"

/*------------------------------ Module Types -----------------------------*/

// Identifiers for bitmap assets available through Bitmap_Get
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

/*--------------------------- Function Prototypes --------------------------*/
/****************************************************************************
 Function
   Bitmap_Get

 Parameters
   bitmapID: Identifier of the requested bitmap

 Returns
   const LCD_Bitmap_t*: Pointer to the requested bitmap
   descriptor, or NULL if the identifier is invalid

 Description
   Retrieves a bitmap descriptor from the bitmap library.

   Uses the supplied bitmap identifier to select the
   corresponding compressed image data.

   Returns a pointer to the existing read-only descriptor
   without allocating memory or copying bitmap data.
****************************************************************************/
const LCD_Bitmap_t *Bitmap_Get(Bitmap_ID_t bitmapID);

#endif /* BITMAP_H */