#ifndef TREAT_SERVICE_H
#define TREAT_SERVICE_H

#include <stdbool.h>
#include <stdint.h>
#include "ES_Events.h"

bool InitTreatService(uint8_t Priority);
bool PostTreatService(ES_Event_t ThisEvent);
ES_Event_t RunTreatService(ES_Event_t ThisEvent);

#endif