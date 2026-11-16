#ifndef RESULT_H
#define RESULT_H
 
#include <stdbool.h>
#include <stdint.h>
#include "ES_Events.h"

typedef enum {
    OVEN_YELLOW, OVEN_GREEN, OVEN_RED
} OvenResult_t;
 
 
bool InitResultService(uint8_t Priority);
bool PostResultService(ES_Event_t ThisEvent);
ES_Event_t RunResultService(ES_Event_t ThisEvent);
 
#endif
 