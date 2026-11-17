// IR_HAL.c
#if 0
#include <xc.h>
#include "IR_HAL.h"

void InitIR(void)
{
  TRISASET = (1 << 4);              // RA4 as input (no ANSEL needed, RA4 isn't analog)
  // breadboard without the 10k pull-up? uncomment for testing:
  // CNPUASET = (1 << 4);
}

bool DoorIsOpen(void)
{
  // TODO: test and flip if reversed. The phototransistor pulls the pin LOW when it sees IR.
  // Assumes the door being open means no IR is seen, so the pin reads high.
  return (PORTA & (1 << 4)) != 0;
}


#endif