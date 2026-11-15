#ifndef BUTTON_HAL_H
#define BUTTON_HAL_H

#define NUM_BUTTONS 4

#include <stdbool.h>
#include <stdint.h>

typedef enum {
  BTN_START, BTN_RESET, BTN_MIXER, BTN_OVEN
} Button_t;

void InitButtons(void);
bool ButtonIsPressed(Button_t b);

#endif