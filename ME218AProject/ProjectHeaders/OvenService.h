
#ifndef OVEN_SERVICE_H
#define OVEN_SERVICE_H

#include <stdbool.h>
#include <stdint.h>
#include "ES_Events.h"

// Oven state machine states
typedef enum {
    OVEN_INACTIVE,
    OVEN_WAIT_START,
    OVEN_YELLOW,
    OVEN_GREEN,
    OVEN_RED
} OvenState_t;

// ES Framework service functions
bool InitOvenService(uint8_t Priority);
bool PostOvenService(ES_Event_t ThisEvent);
ES_Event_t RunOvenService(ES_Event_t ThisEvent);

#endif /* OVEN_SERVICE_H */
