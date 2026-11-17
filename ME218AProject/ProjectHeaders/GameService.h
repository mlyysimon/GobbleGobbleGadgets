#ifndef GAMESERVICE_H
#define GAMESERVICE_H
 
#include <stdbool.h>
#include <stdint.h>
#include "ES_Events.h"

typedef enum {
    GAME_INIT, GAME_IDLE, GAME_FRIDGE, GAME_MIXER, GAME_OVEN, GAME_RESULTS, GAME_RESET
} GameState_t;
 
 
bool InitGameService(uint8_t Priority);
bool PostGameService(ES_Event_t ThisEvent);
ES_Event_t RunGameService(ES_Event_t ThisEvent);
 
#endif
 