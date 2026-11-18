
#ifndef MIXER_SERVICE_H
#define MIXER_SERVICE_H

#include <stdbool.h>
#include <stdint.h>
#include "ES_Events.h"

// Mixer state machine states
typedef enum {
    MIXER_INACTIVE,
    MIXER_WAIT_START,
    MIXER_SPINNING
} MixerState_t;

// Hardware initialization
void Servo_HW_Init(void);

// ES Framework service functions
bool InitMixerService(uint8_t Priority);
bool PostMixerService(ES_Event_t ThisEvent);
ES_Event_t RunMixerService(ES_Event_t ThisEvent);

#endif /* MIXER_SERVICE_H */
