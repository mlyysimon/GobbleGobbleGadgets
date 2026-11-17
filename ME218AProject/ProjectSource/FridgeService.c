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
#include <stdlib.h>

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
#define MESSAGE_TIME 5000
#define QUANTITY_BAR_WIDTH 230
#define QUANTITY_UPDATE_TIME 50
#define QUANTITY_ACTIVITY_THRESHOLD 10
#define NUM_CORRECT 5

/*---------------------------- Module Variables ---------------------------*/
//module level Priority variable
static uint8_t MyPriority;
static FridgeState_t CurrentState;
static uint16_t lastQuantityADC;
static uint8_t selectedIngredient; // user selection
static uint16_t currentQuantity;
static bool purchased[FRIDGE_NUM_INGREDIENTS];
static char quantities[FRIDGE_NUM_INGREDIENTS][QUANTITY_LENGTH + 1];
static bool continueSelected;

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

static const bool correctPurchase[FRIDGE_NUM_INGREDIENTS] = {
    true,        // pumpkin
    false,       // sweet potato
    true,        // butter
    false,       // broccoli
    false,       // turkey
    true,        // flour
    true,        // eggs
    true         // milk
};

static const uint16_t correctQuantities[NUM_CORRECT] = {
    480,       // pumpkin
    8,         // butter
    170,        // flour
    2,         // eggs
    12        // milk
};

// Private Function Prototypes
static uint16_t GetJoystickQuantity(uint16_t adc);
static bool HasPurchasedIngredients(void);
static uint8_t CalculateFridgeScore(void);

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
                        
                        // Reset all parameters for new game
                        for (uint8_t i = 0; i < FRIDGE_NUM_INGREDIENTS; i++) {
                            purchased[i] = false;
                            quantities[i][0] = '\0';
                        }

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
                        
                        // track last ADC state
                        lastQuantityADC = adc;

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

                        // Check whether joystick moved significantly, refresh inactivity timer
                        if (abs(adc - lastQuantityADC) >= QUANTITY_ACTIVITY_THRESHOLD) {

                            ES_Event_t ActivityEvent;
                            ActivityEvent.EventType = ES_USER_ACTIVITY;
                            ActivityEvent.EventParam = 0;
                            PostGameService(ActivityEvent);

                            lastQuantityADC = adc;
                        }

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
                        
                        // if quantity is set to 0, treat as removing ingredient
                        if (currentQuantity == 0) {
                            purchased[selectedIngredient] = false;
                            quantities[selectedIngredient][0] = '\0';
                        } else {
                            // Save purchased ingredients
                            purchased[selectedIngredient] = true;
                            snprintf(quantities[selectedIngredient], sizeof(quantities[selectedIngredient]), "%u %s", (unsigned int)currentQuantity, IngredientUnits[selectedIngredient]);
                        }
                        
                        // Move to Fridge choice state and screen
                        CurrentState = FRIDGE_CHOICE;
                        continueSelected = false;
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

                case ES_JOYSTICK:
                    if (ThisEvent.EventParam == JOY_UP) {
                        continueSelected = true;
                        FridgeDisplay_SetChoice(continueSelected);
                        break;
                    } else if (ThisEvent.EventParam ==JOY_DOWN) {
                        continueSelected = false;
                        FridgeDisplay_SetChoice(continueSelected);
                        break;
                    }
                    break;

                case ES_BUTTON:
                    if (ThisEvent.EventParam == BUTTON_ACTION) {
                        if (continueSelected) {
                            CurrentState = FRIDGE_SELECT_INGREDIENT;
                            FridgeDisplay_ShowIngredients(purchased, quantities);
                        } else {
                            // check if there are purchased ingredients
                            if (HasPurchasedIngredients()) {
                                // get score based off of ingredients gotten and their quantity
                                uint8_t score = CalculateFridgeScore();

                                // post to main game what score is
                                ES_Event_t ScoreEvent;
                                ScoreEvent.EventType = ES_SCORE;
                                ScoreEvent.EventParam = score;
                                PostGameService(ScoreEvent);

                                // move to waiting for fridge door to close and display an image for that
                                CurrentState = FRIDGE_WAIT_CLOSE;
                                FridgeDisplay_CloseDoor();
                            } else {
                                KitchenDisplay_ShowMessage("Hmm... strange... looks like you haven't selected any ingredients.");
                            }

                            ES_Timer_InitTimer(F_MESSAGE_TIMER, MESSAGE_TIME);
                        }
                    }
                    break;

                default:
                    break;
            }

            break;

        case FRIDGE_WAIT_CLOSE:
            switch (ThisEvent.EventType) {

                case ES_NEW_KEY:
                    if (ThisEvent.EventParam == 'c') {
                        DB_printf("Closing fridge\r\n");
                        ES_Timer_StopTimer(F_MESSAGE_TIMER);
                        CurrentState = FRIDGE_INACTIVE;

                        ES_Event_t ThisEvent;
                        ThisEvent.EventType = ES_MOVE_STATE;
                        ThisEvent.EventParam = GAME_MIXER;
                        PostGameService(ThisEvent);
                    }
                    break;

                case ES_TIMEOUT:
                    if (ThisEvent.EventParam == F_MESSAGE_TIMER) {
                        KitchenDisplay_ShowMessage("HEY! ELECTRICITY COSTS MONEY YOU KNOW? BE RESPECTFUL GOBBLE!");
                    }
                    break;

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

/****************************************************************************
 Function
  HasPurchasedIngredients

 Description
  Checks if user has purchased ingredients, returns bool
****************************************************************************/
static bool HasPurchasedIngredients(void) {
    for (uint8_t i = 0; i < FRIDGE_NUM_INGREDIENTS; i++) {
        if (purchased[i]) {
            return true;
        }
    }

    return false;
}

/****************************************************************************
 Function
  CalculateFridgeScore

 Description
  Calculates score of ingredients gotten and the correct quantities
****************************************************************************/
static uint8_t CalculateFridgeScore(void) {
    bool purchaseCorrect = true;
    bool quantitiesCorrect = true;
    uint8_t quantityIndex = 0;
    uint16_t number;

    for (uint8_t i = 0; i < FRIDGE_NUM_INGREDIENTS; i++) {

        // Check whether correct ingredients were purchased
        if (purchased[i] != correctPurchase[i]) {
            purchaseCorrect = false;
        }

        if (correctPurchase[i]) {
            number = atoi(quantities[i]);
            if (number != correctQuantities[quantityIndex]) {
                quantitiesCorrect = false;
            }

            quantityIndex++;
        }
    }

    uint8_t score = 0;

    if (purchaseCorrect && quantitiesCorrect) {
        score = 11;
    } else if (purchaseCorrect) {
        score = 10;
    } else if (quantitiesCorrect) {
        score = 1;
    }

    return score;
}

/*------------------------------ End of file ------------------------------*/

