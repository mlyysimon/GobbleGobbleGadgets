#ifndef BUTTON_SERVICE_H
#define BUTTON_SERVICE_H

#include <stdbool.h>
#include <stdint.h>

#include "ES_Events.h"

bool InitButtonService(uint8_t Priority);
bool PostButtonService(ES_Event_t ThisEvent);
ES_Event_t RunButtonService(ES_Event_t ThisEvent);

#endif