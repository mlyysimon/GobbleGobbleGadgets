// IR_HAL.c

#include <xc.h>
#include "IR_HAL.h"

#define IR_PIN 4

void InitIR(void) {
  TRISASET = (1 << IR_PIN);
}

bool DoorIsOpen(void) {
  return (PORTA & (1 << IR_PIN)) != 0;
}