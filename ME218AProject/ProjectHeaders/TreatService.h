
#ifndef TREAT_SERVICE_H
#define TREAT_SERVICE_H

#include <stdbool.h>
#include <stdint.h>
#include "ES_Events.h"

// Treat state machine states
typedef enum {
    TREAT_IDLE,
    TREAT_MOVING_TO_DROP,
    TREAT_PAUSED_AT_DROP,
    TREAT_MOVING_TO_LOAD
} TreatState_t;

// Hardware initialization
bool Treat_HW_Init(void);

// ES Framework service functions
bool InitTreatService(uint8_t Priority);
bool PostTreatService(ES_Event_t ThisEvent);
ES_Event_t RunTreatService(ES_Event_t ThisEvent);

#endif /* TREAT_SERVICE_H */
