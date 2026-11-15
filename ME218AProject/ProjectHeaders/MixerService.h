#ifndef MIXER_SERVICE_H
#define MIXER_SERVICE_H
 
#include <stdbool.h>
#include <stdint.h>
#include "ES_Events.h"
 
bool InitMixerService(uint8_t Priority);
bool PostMixerService(ES_Event_t ThisEvent);
ES_Event_t RunMixerService(ES_Event_t ThisEvent);
 
#endif
 