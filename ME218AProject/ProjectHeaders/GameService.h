/****************************************************************************

  Header file for Game Service

 ****************************************************************************/

#ifndef GAME_SERVICE_H
#define GAME_SERVICE_H

#include <stdint.h>
#include <stdbool.h>

#include "ES_Events.h"
// Public Function Prototypes

bool InitGameService(uint8_t Priority);
bool PostGameService(ES_Event_t ThisEvent);
ES_Event_t RunGameService(ES_Event_t ThisEvent);

#endif /* GAME_SERVICE_H */
