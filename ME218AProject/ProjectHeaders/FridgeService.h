/****************************************************************************

  Header file for Fridge Service

 ****************************************************************************/

#ifndef FRIDGE_SERVICE_H
#define FRIDGE_SERVICE_H

#include <stdint.h>
#include <stdbool.h>

#include "ES_Events.h"
// Public Function Prototypes

typedef enum {
    FRIDGE_INACTIVE,
    FRIDGE_WAIT_OPEN,
    FRIDGE_SELECT_INGREDIENT,
    FRIDGE_SELECT_QUANTITY,
    FRIDGE_CHOICE,
    FRIDGE_WAIT_CLOSE,
} FridgeState_t;

bool InitFridgeService(uint8_t Priority);
bool PostFridgeService(ES_Event_t ThisEvent);
ES_Event_t RunFridgeService(ES_Event_t ThisEvent);

#endif /* FRIDGE_SERVICE_H */
