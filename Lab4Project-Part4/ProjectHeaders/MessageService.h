/****************************************************************************

  Header file for MessageService

 ****************************************************************************/

#ifndef MESSAGESERVICE_H
#define MESSAGESERVICE_H

#include <stdint.h>
#include <stdbool.h>

#include "ES_Events.h"

// Public Function Prototypes

bool InitMessageService(uint8_t Priority);
bool PostMessageService(ES_Event_t ThisEvent);
ES_Event_t RunMessageService(ES_Event_t ThisEvent);

#endif /* MESSAGESERVICE_H */