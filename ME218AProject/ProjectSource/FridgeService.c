/****************************************************************************
 Module
   FridgeService.c

 Description
   This is the Fridge sub-service for the ME218A Project

 Notes

 History
 When           Who     What/Why
 -------------- ---     --------
 11/16/26.      MS      Start coding
****************************************************************************/
/*----------------------------- Include Files -----------------------------*/
// This module
#include "../ProjectHeaders/GameService.h"
#include "../ProjectHeaders/FridgeService.h"

// Hardware
#include <xc.h>
#include <stdint.h>
#include <stdio.h>

// Event & Services Framework
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "ES_DeferRecall.h"
#include "terminal.h"
#include "dbprintf.h"
#include "../LCD_HAL.h"
#include "../KitchenDisplay.h"
#include "../FridgeDisplay.h"
#include "../Joystick_HAL.h"
#include "../Button_HAL.h"

/*----------------------------- Module Defines ----------------------------*/
#define MESSAGE_TIME 3500
#define QUANTITY_BAR_WIDTH 230
#define QUANTITY_UPDATE_TIME 50

/*---------------------------- Module Variables ---------------------------*/
//module level Priority variable
static uint8_t MyPriority;
static FridgeState_t CurrentState;
static uint8_t selectedIngredient; // user selection
static uint16_t currentQuantity;
static bool purchased[FRIDGE_NUM_INGREDIENTS];
static char quantities[FRIDGE_NUM_INGREDIENTS][QUANTITY_LENGTH + 1];

static const char *const IngredientUnits[FRIDGE_NUM_INGREDIENTS] = {
    "grams",        // pumpkin
    "grams",        // sweet potato
    "tbsp",         // butter
    "florets",      // broccoli
    "turkeys",      // turkey
    "grams",        // flour
    "eggs",         // eggs
    "fl oz"        // milk
};

static const uint16_t maxQuantities[FRIDGE_NUM_INGREDIENTS] = {
    600,       // pumpkin
    600,       // sweet potato
    12,         // butter
    20,         // broccoli
    5,          // turkey
    500,        // flour
    12,         // eggs
    32        // milk
};

static const uint8_t quantitySteps[FRIDGE_NUM_INGREDIENTS] = {
    10,  // pumpkin (grams)
    10,  // sweet potato (grams)
    1,   // butter (tbsp)
    1,   // broccoli (florets)
    1,   // turkey (turkeys)
    10,  // flour (grams)
    1,   // eggs
    1    // milk (fl oz)
};

// Private Function Prototypes
static uint16_t GetJoystickQuantity(uint16_t adc);

/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
     InitFridgeService

 Parameters
     uint8_t : the priorty of this service

 Returns
     bool, false if error in initialization, true otherwise

 Description
     Saves away the priority, and does any
     other required initialization for this service
****************************************************************************/
bool InitFridgeService(uint8_t Priority) {
  MyPriority = Priority;
  CurrentState = FRIDGE_INACTIVE;
  selectedIngredient = FRIDGE_PUMPKIN;

  DB_printf( "Fridge Initialized!\r\n");

  return true;
}

/****************************************************************************
 Function
     PostFridgeService

 Parameters
     ES_Event ThisEvent ,the event to post to the queue

 Returns
     bool false if the Enqueue operation failed, true otherwise

 Description
     Posts an event to this state machine's queue
****************************************************************************/
bool PostFridgeService(ES_Event_t ThisEvent) {
  return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
    RunFridgeService

 Parameters
   ES_Event : the event to process

 Returns
   ES_Event, ES_NO_EVENT if no error ES_ERROR otherwise

 Description
   add your description here
****************************************************************************/
ES_Event_t RunFridgeService(ES_Event_t ThisEvent) {
    ES_Event_t ReturnEvent;
    ReturnEvent.EventType = ES_NO_EVENT; // assume no errors

    // if received instruction to reset, move back to fridge inactive state and reset display
    if (ThisEvent.EventType == ES_MOVE_STATE && ThisEvent.EventParam == FRIDGE_INACTIVE) {
        CurrentState = FRIDGE_INACTIVE;
        ES_Timer_StopTimer(F_MESSAGE_TIMER);
        ES_Timer_StopTimer(F_QUANTITY_TIMER);
        LCD_FillScreen(LCD_FRIDGE, 0x0000);
    }

    switch (CurrentState) {
        case FRIDGE_INACTIVE:
            switch (ThisEvent.EventType) {

                case ES_MOVE_STATE:

                    // from main game state, ready to start fridge
                    if (ThisEvent.EventParam == FRIDGE_WAIT_OPEN) {
                        
                        // Reset purchase data for new game
                        for (uint8_t i = 0; i < FRIDGE_NUM_INGREDIENTS; i++) {
                            purchased[i] = false;
                            quantities[i][0] = '\0';
                        }

                        // Reset first ingredient for new game
                        selectedIngredient = FRIDGE_PUMPKIN;

                        // Move to next state
                        CurrentState = FRIDGE_WAIT_OPEN;
                        FridgeDisplay_Init(purchased, quantities);
                        DB_printf("Fridge entered WAIT_OPEN state\r\n");
                    }
                    break;

                default:
                    break;
            }

            break;

        case FRIDGE_WAIT_OPEN:
            switch (ThisEvent.EventType) {

                // User opens fridge
                case ES_NEW_KEY:
                    if (ThisEvent.EventParam == 'o') {
                        DB_printf("Opening fridge\r\n");

                        // move to next state
                        CurrentState = FRIDGE_SELECT_INGREDIENT;
                    }

                default:
                    break;
            }

            break;

        case FRIDGE_SELECT_INGREDIENT:
            switch (ThisEvent.EventType) {

                // User attempts to close the fridge
                case ES_NEW_KEY:
                    if (ThisEvent.EventParam == 'c') {
                        DB_printf("Closing fridge\r\n");

                        // display a warning message on the kitchen display, set a message timer
                        KitchenDisplay_ShowMessage("Hmm... strange... looks like you haven't selected any ingredients.");
                        ES_Timer_InitTimer(F_MESSAGE_TIMER, MESSAGE_TIME);
                    }
                    break;

                // User is moving joystick to select ingredients
                case ES_JOYSTICK: {

                    // track ingredient they're currently on
                    uint8_t nextIngredient = selectedIngredient;

                    // based on joystick deflection, change selected ingredient
                    switch (ThisEvent.EventParam) {
                        case JOY_UP:
                            if (selectedIngredient >= 2) {
                                nextIngredient -= 2;
                            }
                            break;

                        case JOY_LEFT:
                            if (selectedIngredient % 2 == 1) {
                                nextIngredient--;
                            }
                            break;
                        
                        case JOY_DOWN:
                            if (selectedIngredient < FRIDGE_NUM_INGREDIENTS - 2) {
                                nextIngredient += 2;
                            }
                            break;

                        case JOY_RIGHT:
                            if (selectedIngredient % 2 == 0) {
                                nextIngredient++;
                            }
                            break;

                        default:
                            break;
                    }
                    
                    // if the joystick was moved, make the new ingredient the selected ingredient and display highlighted border
                    if (nextIngredient != selectedIngredient) {
                        selectedIngredient = nextIngredient;
                        FridgeDisplay_SetSelection(selectedIngredient, purchased);
                    }
                }
                    break;
            
                case ES_BUTTON: {

                    // User selects this ingredient
                    if (ThisEvent.EventParam == BUTTON_ACTION) {
                        // Get the current joystick state
                        uint16_t adc = Joystick_ReadX();

                        // calculate the quantity and the bar fill amount according to the state  
                        currentQuantity = GetJoystickQuantity(adc);
                        uint16_t barWidth = ((uint32_t)adc * QUANTITY_BAR_WIDTH) / 1023;

                        // move to quantity selection state and show new screen
                        CurrentState = FRIDGE_SELECT_QUANTITY;
                        FridgeDisplay_ShowQuantity(selectedIngredient,IngredientUnits[selectedIngredient], currentQuantity, barWidth);

                        // start a timer to keep updating quantity from joystick movement
                        ES_Timer_InitTimer(F_QUANTITY_TIMER, QUANTITY_UPDATE_TIME);
                    }
                }
                    break;
                
                case ES_TIMEOUT:
                    // if a warning message was sent, return to fridge bitmap when done reading
                    if (ThisEvent.EventParam == F_MESSAGE_TIMER) {
                        KitchenDisplay_ShowImage(BITMAP_FRIDGE_OPEN);
                    }

                default:
                    break;
            }

            break;

        case FRIDGE_SELECT_QUANTITY:
            switch (ThisEvent.EventType) {

                // User attempts to close the fridge
                case ES_NEW_KEY:
                    if (ThisEvent.EventParam == 'c') {
                        DB_printf("Closing fridge\r\n");

                        // Display a warning message in the kitchen display and set a timer for reading the message
                        KitchenDisplay_ShowMessage("You haven't chosen the amount, yet! Do you think these decisions happen automatically?");
                        ES_Timer_InitTimer(F_MESSAGE_TIMER, MESSAGE_TIME);
                    }
                    break;
                
                case ES_TIMEOUT:
                    // Check joystick position
                    if (ThisEvent.EventParam == F_QUANTITY_TIMER) {
                        // Read current joystick position
                        uint16_t adc = Joystick_ReadX();

                        // Calculate quantity and bar width
                        currentQuantity = GetJoystickQuantity(adc);
                        uint16_t barWidth = ((uint32_t)adc * QUANTITY_BAR_WIDTH) / 1023;

                        // Update only changed regions of the screen
                        FridgeDisplay_UpdateQuantity(currentQuantity, barWidth);

                        // Restart timer for next update
                        ES_Timer_InitTimer(F_QUANTITY_TIMER, QUANTITY_UPDATE_TIME);

                    // if door was closed and a message sent, go back to showing fridge icon
                    } else if (ThisEvent.EventParam == F_MESSAGE_TIMER) {
                        KitchenDisplay_ShowImage(BITMAP_FRIDGE_OPEN);
                    }
                    break;

                case ES_BUTTON: {
                    // user confirmed amount they wanted
                    if (ThisEvent.EventParam == BUTTON_ACTION) {
                        // stop checking for quantity updates
                        ES_Timer_StopTimer(F_QUANTITY_TIMER);
                        
                        // Save purchased ingredients
                        purchased[selectedIngredient] = true;
                        snprintf(quantities[selectedIngredient], sizeof(quantities[selectedIngredient]), "%u %s", (unsigned int)currentQuantity, IngredientUnits[selectedIngredient]);
                        
                        // Move to Fridge choice state and screen
                        CurrentState = FRIDGE_CHOICE;
                        FridgeDisplay_ShowChoice();
                    }
                }
                    break;

                default:
                    break;
            }

            break;

        case FRIDGE_CHOICE:
            switch (ThisEvent.EventType) {

                case ES_NEW_KEY:
                    if (ThisEvent.EventParam == 'c') {
                        DB_printf("Closing fridge\r\n");
                        KitchenDisplay_ShowMessage("You're not quite done with the fridge yet.");
                        ES_Timer_InitTimer(F_MESSAGE_TIMER, MESSAGE_TIME);
                    }
                    break;
                
                case ES_TIMEOUT:
                    if (ThisEvent.EventParam == F_MESSAGE_TIMER) {
                        KitchenDisplay_ShowImage(BITMAP_FRIDGE_OPEN);
                    }
                    break;

                default:
                    break;
            }

            break;

        case FRIDGE_WAIT_CLOSE:
            switch (ThisEvent.EventType) {

                default:
                    break;
            }

            break;

        default:
            break;
        }

    return ReturnEvent;
}

// Private Helpers

/****************************************************************************
 Function
  GetJoystickQuantity

 Description
  Convert adc readings to quantity
****************************************************************************/
static uint16_t GetJoystickQuantity(uint16_t adc) {

    // look up the max and increment values for the current selected ingredient
    uint16_t maxQuantity = maxQuantities[selectedIngredient];
    uint16_t step = quantitySteps[selectedIngredient];

    if (adc > 1023) {
        adc = 1023;
    }

    // calculate number of possible increments
    uint16_t numSteps = maxQuantity / step;

    // map ADC to a step index, rounding to nearest
    uint16_t selectedStep = ((uint32_t) adc * numSteps + 511) / 1023;

    // return the quantity value
    return selectedStep * step;
}

/*------------------------------ End of file ------------------------------*/

