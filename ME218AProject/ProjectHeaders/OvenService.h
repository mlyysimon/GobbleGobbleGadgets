#ifndef OVEN_SERVICE_H
#define OVEN_SERVICE_H
 
#include <stdbool.h>
#include <stdint.h>
#include "ES_Events.h"


bool InitOvenService(uint8_t Priority);
bool PostOvenService(ES_Event_t ThisEvent);
ES_Event_t RunOvenService(ES_Event_t ThisEvent);
 
#endif
 