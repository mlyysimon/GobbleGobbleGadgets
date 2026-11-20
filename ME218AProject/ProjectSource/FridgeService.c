/****************************************************************************
 Module
   FridgeService.c

 Description
    State machine managing ingredient selection and quantity entry
    during the fridge phase of the cooking game.

    Handles fridge door events, joystick navigation, ingredient
    purchasing, quantity selection, and scoring.

    Updates the fridge display based on user interactions and
    reports completion and scoring results to GameService.

 History
    When           Who     What/Why
    -------------- ---     --------
    11/16/26       MS      Start coding
    11/18/26       MS      Refactoring
****************************************************************************/
/*----------------------------- Include Files -----------------------------*/
// This module
#include "FridgeService.h"

// Standard Libraries
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

// Event & Services Framework
#include "ES_Configure.h"
#include "ES_Framework.h"

// Game Service
#include "GameService.h"

// Displays
#include "LCD_HAL.h"
#include "KitchenDisplay.h"
#include "FridgeDisplay.h"

// Hardware
#include "Joystick_HAL.h"
#include "Button_HAL.h"
#include "IR_HAL.h"

// Debugging
#include "dbprintf.h"

/*----------------------------- Module Defines ----------------------------*/

// Timer durations (milliseconds)
#define MESSAGE_TIME                    3500u       // Fridge warning message duration
#define QUANTITY_UPDATE_TIME            50u         // Joystick quantity polling interval

// Ingredient configuration
#define NUM_CORRECT                     5u          // Number of required recipe ingredients

// Quantity selection
#define QUANTITY_BAR_WIDTH              230u        // Maximum quantity bar width (pixels)
#define QUANTITY_ACTIVITY_THRESHOLD     10u         // Minimum ADC change to register user activity

// Joystick ADC calibration
#define JOYSTICK_ADC_MIN                150u        // Minimum usable ADC reading
#define JOYSTICK_ADC_MAX                900u        // Maximum usable ADC reading

/*---------------------------- Module Variables ---------------------------*/
// Event framework and state machine
static uint8_t MyPriority;
static FridgeState_t CurrentState;

// Ingredient selection
static uint8_t selectedIngredient;                                      // Currently highlighted ingredient
static bool purchased[FRIDGE_NUM_INGREDIENTS];                          // Purchase status of each ingredient
static bool continueSelected;                                           // True if player chooses to select more ingredients

// Quantity selection
static uint16_t currentQuantity;                                        // Quantity mapped from joystick position
static uint16_t lastQuantityADC;                                        // Last ADC reading used for activity detection
static char quantities[FRIDGE_NUM_INGREDIENTS][QUANTITY_LENGTH + 1];    // Quantity purchased for each ingredient (strings)

/*
 * Ingredient configuration:
 *
 * IngredientUnits, maxQuantities, quantitySteps, and correctPurchase
 * are indexed by the ingredient identifiers defined in FridgeDisplay.h.
 *
 * Each index corresponds to the same ingredient across all four arrays.
 * The ordering must remain consistent with the fridge display layout.
 *
 * correctQuantities contains only the five required recipe ingredients
 * in their original display order:
 * Pumpkin, Butter, Flour, Eggs, Milk.
 *
 * If ingredients are added or reordered, update these arrays together
 * to preserve their index relationships.
 */

// Displayed units for each ingredient
static const char *const IngredientUnits[FRIDGE_NUM_INGREDIENTS] = {    
    "grams",        // pumpkin
    "grams",        // sweet potato
    "tbsp",         // butter
    "florets",      // broccoli
    "turkeys",      // turkey
    "grams",        // flour
    "eggs",         // eggs
    "fl oz"         // milk
};

// Maximum selectable quantity for each ingredient
static const uint16_t maxQuantities[FRIDGE_NUM_INGREDIENTS] = {
    600,       // pumpkin
    600,       // sweet potato
    12,        // butter
    20,        // broccoli
    5,         // turkey
    500,       // flour
    12,        // eggs
    32         // milk
};

// Allowed quantity increments for each ingredient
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

// True for ingredients required by the pumpkin pie recipe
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

// Required quantities for the pumpkin pie recipe
static const uint16_t correctQuantities[NUM_CORRECT] = {
    480,       // pumpkin
    8,         // butter
    170,       // flour
    2,         // eggs
    12         // milk
};

/*----------------------- Private Function Prototypes ----------------------*/
// Map joystick ADC readings to ingredient quantity and bar width
static uint16_t GetJoystickQuantity(uint16_t adc);
static uint16_t GetQuantityBarWidth(uint16_t adc);

// Validate ingredient purchases and calculate fridge score
static bool HasPurchasedIngredients(void);
static uint8_t CalculateFridgeScore(void);

/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
   InitFridgeService

 Parameters
   Priority: Service priority assigned by the event framework

 Returns
   bool: True after successful initialization

 Description
   Stores the assigned service priority and initializes the
   fridge state machine to FRIDGE_INACTIVE.

   Prints an initialization message to the debug terminal.

 Notes
   Ingredient selection parameters and the fridge display
   are initialized when the fridge phase begins.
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
   ThisEvent: Event to post to the fridge service queue

 Returns
   bool: True if successfully queued, false otherwise

 Description
   Posts an event to the fridge service's event queue.
****************************************************************************/
bool PostFridgeService(ES_Event_t ThisEvent) {
  return ES_PostToService(MyPriority, ThisEvent);
}


/****************************************************************************
 Function
   RunFridgeService

 Parameters
   ThisEvent: Event to process

 Returns
   ES_Event_t: ES_NO_EVENT after processing the event

 Description
   Processes incoming events for the fridge state machine.

   Handles fridge door detection, ingredient navigation,
   quantity adjustment, purchase confirmation, and scoring.

   Updates the fridge and kitchen displays as needed and
   communicates player activity, scoring, and completion
   events to GameService.

   Global event handling occurs before state-specific processing.
****************************************************************************/
ES_Event_t RunFridgeService(ES_Event_t ThisEvent) {
    ES_Event_t ReturnEvent;
    ReturnEvent.EventType = ES_NO_EVENT; // assuming no errors

    /*----------------------- Global Event Handlers ------------------------*/

    // On reset, stop fridge timers, clear the display, and return to inactive state.
    if (ThisEvent.EventType == ES_MOVE_STATE && ThisEvent.EventParam == FRIDGE_INACTIVE) {
        ES_Timer_StopTimer(F_MESSAGE_TIMER);
        ES_Timer_StopTimer(F_QUANTITY_TIMER);

        // Skip the screen clear if the fridge is already inactive.
        if (CurrentState != FRIDGE_INACTIVE) {
            LCD_FillScreen(LCD_FRIDGE, 0x0000);
        }

        CurrentState = FRIDGE_INACTIVE;
    }

    // Report door-open and door-close events as player activity during ingredient selection, refreshing GameService's inactivity timer.
    if ((ThisEvent.EventType == ES_DOOR_OPEN || ThisEvent.EventType == ES_DOOR_CLOSED) 
        && (CurrentState != FRIDGE_INACTIVE && CurrentState != FRIDGE_WAIT_CLOSE)) {
        ES_Event_t ActivityEvent;
        ActivityEvent.EventType = ES_USER_ACTIVITY;
        ActivityEvent.EventParam = 0;
        PostGameService(ActivityEvent);
    }

    /*--------------------------- State Machine ----------------------------*/

    switch (CurrentState) {

        // Fridge is inactive until GameService begins ingredient selection
        case FRIDGE_INACTIVE:
            switch (ThisEvent.EventType) {

                case ES_MOVE_STATE:

                    // GameService requests the fridge phase to begin
                    if (ThisEvent.EventParam == FRIDGE_WAIT_OPEN) {
                        
                        // Clear previous purchases and quantity selections
                        for (uint8_t i = 0; i < FRIDGE_NUM_INGREDIENTS; i++) {
                            purchased[i] = false;
                            quantities[i][0] = '\0';
                        }

                        // Reset ingredient navigation and quantity selection
                        selectedIngredient = FRIDGE_PUMPKIN;
                        lastQuantityADC = 0;
                        currentQuantity = 0;
                        continueSelected = false;

                        // Initialize the fridge display and wait for the door to open
                        CurrentState = FRIDGE_WAIT_OPEN;
                        FridgeDisplay_Init(purchased, quantities);
                        DB_printf("Fridge entered WAIT_OPEN\r\n");

                        // If the door is already open, post a door event to begin selection
                        if (DoorIsOpen()) {
                            ES_Event_t DoorEvent;
                            DoorEvent.EventType = ES_DOOR_OPEN;
                            DoorEvent.EventParam = 0;
                            PostFridgeService(DoorEvent);
                        }
                    }
                    break;

                default:
                    break;
            }
            break;
        
        // Wait for the fridge door to open before allowing ingredient selection
        case FRIDGE_WAIT_OPEN:
            switch (ThisEvent.EventType) {

                // Door has opened, enable ingredient selection
                case ES_DOOR_OPEN:
                    DB_printf("\rOpened\r\n");
                    CurrentState = FRIDGE_SELECT_INGREDIENT;
                    break;

                default:
                    break;
            }
            break;

        // Selecting an ingredient to purchase
        case FRIDGE_SELECT_INGREDIENT:
            switch (ThisEvent.EventType) {

                // If the door closes before ingredient selection is complete, display a warning without changing the fridge state.
                case ES_DOOR_CLOSED:
                    KitchenDisplay_ShowMessage("Hmm... strange... looks like you haven't selected any ingredients.");
                    ES_Timer_InitTimer(F_MESSAGE_TIMER, MESSAGE_TIME);
                    break;

                // If the user is moving joystick, update the display with new selected ingredients
                case ES_JOYSTICK: {
                    DB_printf("\rJoystick moving\r\n");

                    // Track the candidate selection without modifying the current selection
                    uint8_t nextIngredient = selectedIngredient;

                    // Navigate the two-column ingredient grid using joystick direction.
                    // Vertical movement changes the index by 2; horizontal movement by 1.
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
                    
                    // Update the highlighted ingredient only if the selection changed.
                    if (nextIngredient != selectedIngredient) {
                        selectedIngredient = nextIngredient;
                        FridgeDisplay_SetSelection(selectedIngredient, purchased);
                    }
                }
                    break;
            
                
                case ES_BUTTON: {

                    // Action button confirms the highlighted ingredient.
                    if (ThisEvent.EventParam == BUTTON_ACTION) {
                        
                        // Read joystick position and save the initial ADC value for subsequent activity detection.
                        uint16_t adc = Joystick_ReadX();
                        lastQuantityADC = adc;

                        // Calculate the initial quantity and corresponding bar width 
                        currentQuantity = GetJoystickQuantity(adc);
                        uint16_t barWidth = GetQuantityBarWidth(adc);

                        // Enter quantity selection and initialize its display
                        CurrentState = FRIDGE_SELECT_QUANTITY;
                        FridgeDisplay_ShowQuantity(selectedIngredient,IngredientUnits[selectedIngredient], currentQuantity, barWidth);

                        // Begin periodic joystick polling for quantity adjustment.
                        ES_Timer_InitTimer(F_QUANTITY_TIMER, QUANTITY_UPDATE_TIME);
                    }
                }
                    break;
                
                
                case ES_TIMEOUT:
                    
                    // If user attempted to close the door and triggers a warning message, restore the fridge hint
                    if (ThisEvent.EventParam == F_MESSAGE_TIMER) {
                        KitchenDisplay_ShowImage(BITMAP_FRIDGE_OPEN);
                    }
                    break;

                default:
                    break;
            }
            break;

        // Select the quantity of the chosen ingredient to purchase
        case FRIDGE_SELECT_QUANTITY:
            switch (ThisEvent.EventType) {

                // If the door closes before quantity selection is complete, display a warning without changing the fridge state.
                case ES_DOOR_CLOSED:
                    KitchenDisplay_ShowMessage("Huh? How many did you need?");
                    ES_Timer_InitTimer(F_MESSAGE_TIMER, MESSAGE_TIME);
                    break;
                
                case ES_TIMEOUT:
                    
                    // Check joystick position after every 50 ms
                    if (ThisEvent.EventParam == F_QUANTITY_TIMER) {
                        
                        // Read the current joystick position
                        uint16_t adc = Joystick_ReadX();

                        // Report significant joystick movement since the last registered activity to GameService to refresh the inactivity timer
                        if (abs(adc - lastQuantityADC) >= QUANTITY_ACTIVITY_THRESHOLD) {
                            ES_Event_t ActivityEvent;
                            ActivityEvent.EventType = ES_USER_ACTIVITY;
                            ActivityEvent.EventParam = 0;
                            PostGameService(ActivityEvent);

                            lastQuantityADC = adc;
                        }

                        // Convert joystick position to ingredient quantity and bar width
                        currentQuantity = GetJoystickQuantity(adc);
                        uint16_t barWidth = GetQuantityBarWidth(adc);

                        // Refresh the quantity display and schedule the next ADC reading.
                        FridgeDisplay_UpdateQuantity(currentQuantity, barWidth);
                        ES_Timer_InitTimer(F_QUANTITY_TIMER, QUANTITY_UPDATE_TIME);

                    // If user attempted to close the door and triggers a warning message, restore the fridge hint
                    } else if (ThisEvent.EventParam == F_MESSAGE_TIMER) {
                        KitchenDisplay_ShowImage(BITMAP_FRIDGE_OPEN);
                    }
                    break;

                case ES_BUTTON: {
                    
                    // Action button confirms the ingredient quantity
                    if (ThisEvent.EventParam == BUTTON_ACTION) {

                        // Stop joystick polling
                        ES_Timer_StopTimer(F_QUANTITY_TIMER);
                        
                        // A quantity of zero removes the ingredient; otherwise, save its purchase status and quantity.
                        if (currentQuantity == 0) {
                            purchased[selectedIngredient] = false;
                            quantities[selectedIngredient][0] = '\0';
                        } else {
                            purchased[selectedIngredient] = true;
                            snprintf(quantities[selectedIngredient], sizeof(quantities[selectedIngredient]), "%u %s", (unsigned int)currentQuantity, IngredientUnits[selectedIngredient]);
                        }
                        
                        // Ask whether the player wants to select another ingredient.
                        CurrentState = FRIDGE_CHOICE;
                        continueSelected = false;   // defaults to no
                        FridgeDisplay_ShowChoice();
                    }
                }
                    break;

                default:
                    break;
            }
            break;

        // Ask whether user wants to select more ingredients or finish the fridge phase
        case FRIDGE_CHOICE:
            switch (ThisEvent.EventType) {

                // If the door closes before selecting a choice, display a warning message on the kitchen screen
                case ES_DOOR_CLOSED: {
                    KitchenDisplay_ShowMessage("You're not quite done with the fridge yet.");
                    ES_Timer_InitTimer(F_MESSAGE_TIMER, MESSAGE_TIME);
                }
                    break;
                
                // If user attempted to close the door and triggered a warning message, restore the fridge hint
                case ES_TIMEOUT:
                    if (ThisEvent.EventParam == F_MESSAGE_TIMER) {
                        KitchenDisplay_ShowImage(BITMAP_FRIDGE_OPEN);
                    }
                    break;

                // Move between continuing ingredient selection (up) and finishing the fridge phase (down)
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

                    // Pressing the action button confirms selection
                    if (ThisEvent.EventParam == BUTTON_ACTION) {

                        // If continuing, return to the ingredient selection screen
                        if (continueSelected) {
                            CurrentState = FRIDGE_SELECT_INGREDIENT;
                            FridgeDisplay_ShowIngredients(purchased, quantities);

                        // If exiting, check for at least one purchased ingredient
                        } else {

                            // If at least one ingredient is purchased, report score and prepare to exit fridge phase
                            if (HasPurchasedIngredients()) {

                                // Calculate and report fridge score to the GameService
                                uint8_t score = CalculateFridgeScore();
                                ES_Event_t ScoreEvent;
                                ScoreEvent.EventType = ES_SCORE;
                                ScoreEvent.EventParam = score;
                                PostGameService(ScoreEvent);

                                // Prompt the user to close the fridge
                                CurrentState = FRIDGE_WAIT_CLOSE;
                                FridgeDisplay_CloseDoor();

                                // If the door was already closed, post a door event to finish
                                if (!DoorIsOpen()) {
                                    ES_Event_t DoorEvent;
                                    DoorEvent.EventType = ES_DOOR_CLOSED;
                                    DoorEvent.EventParam = 0;
                                    PostFridgeService(DoorEvent);
                                }

                            // If the user has not purchased any ingredients, display a warning message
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

        // Wait for the fridge door to close before advancing to the next phase
        case FRIDGE_WAIT_CLOSE:
            switch (ThisEvent.EventType) {

                case ES_DOOR_CLOSED: {
                    
                    // Stop the message timer and deactivate the fridge service
                    ES_Timer_StopTimer(F_MESSAGE_TIMER);
                    CurrentState = FRIDGE_INACTIVE;
                    
                    // Notify the GameService that the fridge state is complete
                    ES_Event_t GameEvent;
                    GameEvent.EventType = ES_MOVE_STATE;
                    GameEvent.EventParam = GAME_MIXER;
                    PostGameService(GameEvent);

                    // Clear the fridge display
                    LCD_FillScreen(LCD_FRIDGE, 0x0000);
                }
                    break;

                case ES_TIMEOUT:

                    // Remind the player to close the door when the timer expires
                    if (ThisEvent.EventParam == F_MESSAGE_TIMER) {
                        KitchenDisplay_ShowMessage("HEY, CLOSE THE FRIDGE! ELECTRICITY IS EXPENSIVE!");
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

/*---------------------------- Private Helpers ----------------------------*/
/****************************************************************************
 Function
   GetJoystickQuantity

 Parameters
   adc: Joystick ADC reading

 Returns
   uint16_t: Selected quantity for the current ingredient

 Description
   Converts a joystick ADC reading into an ingredient quantity.

   Clamps the ADC reading to the usable range and scales it
   according to the selected ingredient's maximum quantity
   and allowed increment.

   Rounds to the nearest valid quantity increment.
****************************************************************************/
static uint16_t GetJoystickQuantity(uint16_t adc) {
    uint16_t maxQuantity = maxQuantities[selectedIngredient];
    uint16_t step = quantitySteps[selectedIngredient];

    // Clamp joystick reading to usable range
    if (adc < JOYSTICK_ADC_MIN) {
        adc = JOYSTICK_ADC_MIN;
    } else if (adc > JOYSTICK_ADC_MAX) {
        adc = JOYSTICK_ADC_MAX;
    }

    // Normalize ADC to start at zero
    uint16_t normalizedADC = adc - JOYSTICK_ADC_MIN;
    uint16_t adcRange = JOYSTICK_ADC_MAX - JOYSTICK_ADC_MIN;

    // Calculate number of quantity increments
    uint16_t numSteps = maxQuantity / step;

    // Round the normalized ADC position to the nearest quantity step
    uint16_t selectedStep = ((uint32_t)normalizedADC * numSteps + adcRange / 2) / adcRange;

    // Convert the selected step into the ingredient quantity
    return selectedStep * step;
}

/****************************************************************************
 Function
   GetQuantityBarWidth

 Parameters
   adc: Joystick ADC reading

 Returns
   uint16_t: Quantity bar width in pixels

 Description
   Maps the joystick ADC reading to a quantity bar width (in pixels)
   between zero and QUANTITY_BAR_WIDTH.

   Readings outside the usable ADC range are clamped
   to the minimum or maximum bar width.
****************************************************************************/
static uint16_t GetQuantityBarWidth(uint16_t adc) {

    // Clamp joystick reading to usable range
    if (adc <= JOYSTICK_ADC_MIN) {
        return 0;
    } else if (adc >= JOYSTICK_ADC_MAX) {
        return QUANTITY_BAR_WIDTH;
    }

    // Normalize ADC to start at zero
    uint16_t normalizedADC = adc - JOYSTICK_ADC_MIN;
    uint16_t adcRange = JOYSTICK_ADC_MAX - JOYSTICK_ADC_MIN;
    
    // Scale the normalized ADC reading to the quantity bar width
    return ((uint32_t)normalizedADC * QUANTITY_BAR_WIDTH) / adcRange;
}

/****************************************************************************
 Function
   HasPurchasedIngredients

 Returns
   bool: True if at least one ingredient was purchased,
         false otherwise

 Description
   Checks the purchase status of all fridge ingredients.

   Used to prevent the player from finishing the fridge
   phase without purchasing any ingredients.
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

 Returns
    uint8_t: Combined ingredient and quantity score (0, 1, 10, or 11)

 Description
    Evaluates the player's ingredient purchases and quantities
    against the pumpkin pie recipe.

    Ingredient selection:
        +10 = All required ingredients purchased and no extras

    Quantity selection:
        +1 = All purchased required ingredients have correct
            quantities, with at least one required ingredient purchased

    Returns the combined score for GameService to use when
    evaluating the overall cooking game result.
****************************************************************************/
static uint8_t CalculateFridgeScore(void) {
    // Assume both scoring criteria are satisfied until a mismatch is found
    bool purchaseCorrect = true;
    bool quantitiesCorrect = true;

    // Track whether at least one required ingredient was purchased
    bool hasCorrectPurchased = false;

    // Index into correctQuantities, which excludes optional ingredients
    uint8_t quantityIndex = 0;

    // Store the integer value of the quantity
    uint16_t number;

    // Looping through all ingredients
    for (uint8_t i = 0; i < FRIDGE_NUM_INGREDIENTS; i++) {

        // // Verify each ingredient's purchase status matches the recipe.
        if (purchased[i] != correctPurchase[i]) {
            purchaseCorrect = false;
        }

        // Check quantities only for the required recipe ingredients
        if (correctPurchase[i]) {

            // Evaluate the quanitity only if the required ingredient was purchased
            if (purchased[i]) {

                // At least one correct ingredient was purchased
                hasCorrectPurchased = true;

                // Extract the integer value of the amount purchased from the stored string
                number = atoi(quantities[i]);

                // Compare the purchased quantity against the expected quantity
                if (number != correctQuantities[quantityIndex]) {
                    quantitiesCorrect = false;
                }
            }

            // Advance through the array of required quantities
            quantityIndex++;
        }
    }
   
    // At least one correctly purchased ingredient is required to qualify for a quantity point
    if (!hasCorrectPurchased) {
        quantitiesCorrect = false;
    }

    // Calculate score based on ingredient and quantity correctness
    uint8_t score = 10 * purchaseCorrect + quantitiesCorrect;

    return score;
}

/*------------------------------ End of file ------------------------------*/

