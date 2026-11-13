/****************************************************************************
 Module
     BITMAP.c
 Description
     Library of bitmaps for ME218A project
 History
 When           Who     What/Why
 -------------- ---     --------
  11/12/26      MS      Started Coding
*****************************************************************************/

#include "BITMAP.h"
#include <stddef.h>

#define REPEAT_5(color) \
    color, color, color, color, color

#define REPEAT_10(color) \
    REPEAT_5(color), REPEAT_5(color)

#define TEST_ROW(topColor, bottomColor) \
    REPEAT_10(topColor), REPEAT_10(bottomColor)
    
// Private, read-only bitmap data
static const uint16_t chefGobblesPixels[] = {
    0xF800, 0x07E0,
    0x001F, 0xFFFF
};

static const LCD_Bitmap_t chefGobblesBitmap = {
    2,
    2,
    chefGobblesPixels
};

static const uint16_t testPixels[] = {
    // Top 10 rows: white and green
    TEST_ROW(0xFFFF, 0x07E0),
    TEST_ROW(0xFFFF, 0x07E0),
    TEST_ROW(0xFFFF, 0x07E0),
    TEST_ROW(0xFFFF, 0x07E0),
    TEST_ROW(0xFFFF, 0x07E0),
    TEST_ROW(0xFFFF, 0x07E0),
    TEST_ROW(0xFFFF, 0x07E0),
    TEST_ROW(0xFFFF, 0x07E0),
    TEST_ROW(0xFFFF, 0x07E0),
    TEST_ROW(0xFFFF, 0x07E0),

    // Bottom 10 rows: red and blue
    TEST_ROW(0xF800, 0x001F),
    TEST_ROW(0xF800, 0x001F),
    TEST_ROW(0xF800, 0x001F),
    TEST_ROW(0xF800, 0x001F),
    TEST_ROW(0xF800, 0x001F),
    TEST_ROW(0xF800, 0x001F),
    TEST_ROW(0xF800, 0x001F),
    TEST_ROW(0xF800, 0x001F),
    TEST_ROW(0xF800, 0x001F),
    TEST_ROW(0xF800, 0x001F)
};

static const LCD_Bitmap_t testBitmap = {
    20,
    20,
    testPixels
};

const LCD_Bitmap_t *Bitmap_Get(Bitmap_ID_t bitmapID) {
    const LCD_Bitmap_t *returnVal = NULL;

    switch(bitmapID) {
        case BITMAP_CHEF_GOBBLES:
            returnVal = &chefGobblesBitmap;
            break;

        case BITMAP_TEST:
            returnVal = &testBitmap;
            break;
        
        default:
            break;
    }

    return returnVal;
}