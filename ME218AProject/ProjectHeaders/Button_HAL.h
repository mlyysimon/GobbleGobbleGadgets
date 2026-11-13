#ifndef BUTTON_HAL_H
#define BUTTON_HAL_H

#define NUM_BUTTONS 6

#include <stdbool.h>
#include <stdint.h>

typedef enum {
  BTN_GAME_START, BTN_CONFIRM, BTN_MIXER, BTN_OVEN_START, BTN_OVEN_STOP, BTN_RESET
} Button_t;

void InitButtons(void);
bool ButtonIsPressed(Button_t b);

#endif