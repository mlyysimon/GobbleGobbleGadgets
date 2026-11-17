#ifndef RESULT_H
#define RESULT_H
 
#include <stdbool.h>
#include <stdint.h>
#include "ES_Events.h"

typedef enum {
    RESULT_YELLOW, RESULT_GREEN, RESULT_RED
} OvenResult_t;
 
 
bool InitResultService(uint8_t Priority);
bool PostResultService(ES_Event_t ThisEvent);
ES_Event_t RunResultService(ES_Event_t ThisEvent);
 
#endif
 