/****************************************************************************

  Header file for LEDService

 ****************************************************************************/

#ifndef LEDSERVICE_H
#define LEDSERVICE_H

#include <stdint.h>
#include <stdbool.h>

#include "ES_Events.h"

// Public Function Prototypes

bool InitLEDService(uint8_t Priority);
bool PostLEDService(ES_Event_t ThisEvent);
ES_Event_t RunLEDService(ES_Event_t ThisEvent);

#endif /* LED_SERVICE_H */