/****************************************************************************

  Header file for KeyService

 ****************************************************************************/

#ifndef KEYSERVICE_H
#define KEYSERVICE_H

#include <stdint.h>
#include <stdbool.h>

#include "ES_Events.h"

// Public Function Prototypes

bool InitKeyService(uint8_t Priority);
bool PostKeyService(ES_Event_t ThisEvent);
ES_Event_t RunKeyService(ES_Event_t ThisEvent);

#endif /* KEYSERVICE_H */