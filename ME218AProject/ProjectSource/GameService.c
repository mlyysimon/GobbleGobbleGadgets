/****************************************************************************
 Module
   GameService.c

 Description
   Main state machine coordinating the cooking game.

   Manages game progression through the introduction, fridge,
   mixer, oven, and results phases. Handles inactivity detection,
   game timing, scoring, and reset behavior.
   
   Delegates individual cooking operations to subsystem services.

 History
    When           Who     What/Why
    -------------- ---     --------
    11/14/26       MS      Start coding
    11/18/26       MS      Refactoring
****************************************************************************/
/*----------------------------- Include Files -----------------------------*/
// This module
#include "GameService.h"

// Event & Services Framework
#include "ES_Configure.h"
#include "ES_Framework.h"

// Subsystem Services
#include "FridgeService.h"
#include "MixerService.h"
#include "OvenService.h"
#include "TreatService.h"

// Display
#include "KitchenDisplay.h"

// Hardware
#include "Button_HAL.h"

// Debugging
#include "terminal.h"
#include "dbprintf.h"

/*----------------------------- Module Defines ----------------------------*/

// Time durations (milliseconds)
#define INACTIVE_TIME           20000u   // Maximum allowed inactivity duration
#define MESSAGE_TIME            3500u    // Kitchen message display duration
#define RESULT_TIME             4000u    // Results message display duration
#define GAME_TICK_TIME          1000u    // Interval between elapsed game time updates
#define GAME_TIME_LIMIT_SECONDS 100u     // Maximum gameplay duration (seconds)

// Introduction sequence
#define NUM_INTRO_MESSAGES  4u           // Number of introduction messages

// Display colors
#define KITCHEN_BG_COLOR       0xF52B     // Warm orange
#define FRIDGE_BUTTON_COLOR    0xF652     // Dark brown
#define MIXER_BUTTON_COLOR     0x7041     // Dark red
#define OVEN_BUTTON_COLOR      0xFCC0     // Light orange-yellow

/*---------------------------- Module Variables ---------------------------*/

// Event framework and state machine
static uint8_t MyPriority;
static GameState_t CurrentState;

// Introduction sequence
static uint8_t introIndex;      // Index of the next introduction message to display
static const char* const introMessages[NUM_INTRO_MESSAGES] = {
    "Ahh.. Gorbon Gabsey sent me a new chef? Good gravy... Well, let's see what you can do!",
    "Today, we'll be making...\n...\n...\n... PUMPKIN PIE!",
    "I'll show you hints for each step, but don't expect me to hold your wing.",
    "Now, let's get cooking! Chop chop!"
};

// Game scoring
static uint8_t fridgeScore;
static uint8_t ovenScore;

// Game timer
static uint32_t gameElapsedSeconds = 0;

/*----------------------- Private Function Prototypes ----------------------*/
static uint8_t CalculateOverallScore(void);
static void ResetGame(void);
static void DispenseTreat(void);
static void ResetSubsystems(void);

/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
    InitGameService

 Parameters
    Priority: Service priority assigned by the event framework

 Returns
    bool: True if the initialization event was successfully posted,
        false otherwise

 Description
    Initializes the main game state machine by setting GAME_INIT
    as the initial state and clearing the introduction index,
    game scores, and elapsed game time.

    Stores the assigned service priority, clears the debug
    terminal, and posts ES_INIT to begin processing.

 Notes
    Hardware initialization is handled separately before the
    event framework starts.
****************************************************************************/
bool InitGameService(uint8_t Priority) {
    ES_Event_t ThisEvent;

    // Initialize framework variables
    MyPriority = Priority;
    CurrentState = GAME_INIT;

    // Initialize game parameters
    introIndex = 0;
    fridgeScore = 0;
    ovenScore = 0;
    gameElapsedSeconds = 0;

    // Clear the debug terminal and print initialization status
    clrScrn();
    DB_printf( "\rGame Initialization!\r\n");

    // Post the initial transition event
    ThisEvent.EventType = ES_INIT;
    ThisEvent.EventParam = 0;
    return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
    PostGameService

 Parameters
    ES_Event_t ThisEvent, the event to post to the game service queue

 Returns
    bool: True if successfully queued, false otherwise

 Description
    Posts an event to the main game service's event queue.
****************************************************************************/
bool PostGameService(ES_Event_t ThisEvent) {
  return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
    RunGameService

 Parameters
   ES_Event_t ThisEvent, the event to process

 Returns
   ES_Event_t ES_NO_EVENT, after processing the event

 Description
   Processes events for the main game state machine.

   Coordinates game progression, inactivity detection, elapsed
   game time, subsystem transitions, scoring, and reset behavior.

   Global event handling occurs before state-specific processing.
****************************************************************************/
ES_Event_t RunGameService(ES_Event_t ThisEvent) {
    ES_Event_t ReturnEvent;
    ReturnEvent.EventType = ES_NO_EVENT; // assuming no errors
    bool enteringReset = false;          // track if resetting the game

    /*----------------------- Global Event Handlers ------------------------*/

    // Restart inactivity timer when player activity is detected during the fridge, mixer, or oven phases.
    if ((ThisEvent.EventType == ES_BUTTON || ThisEvent.EventType == ES_JOYSTICK || ThisEvent.EventType == ES_USER_ACTIVITY) 
        && (CurrentState == GAME_FRIDGE || CurrentState == GAME_MIXER || CurrentState == GAME_OVEN)) {
        ES_Timer_InitTimer(INACTIVITY_TIMER, INACTIVE_TIME);
    }

    // If inactive for 20 seconds during the fridge, mixer, or oven phases, trigger a reset, and display a message on the kitchen screen
    // Message timer started to give user time to see the message
    if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == INACTIVITY_TIMER 
        && (CurrentState == GAME_FRIDGE || CurrentState == GAME_MIXER || CurrentState == GAME_OVEN)) {
        CurrentState = GAME_RESET;
        enteringReset = true;
        KitchenDisplay_ShowInactiveMessage();
        ES_Timer_InitTimer(MESSAGE_TIMER, MESSAGE_TIME);
    }

    // If the user presses the reset button during the start, fridge, mixer, and oven phases, trigger a reset, and display a message on the kitchen screen
    // Message timer started to give user time to see the message
    if (ThisEvent.EventType == ES_BUTTON && ThisEvent.EventParam == BUTTON_RESET 
        && (CurrentState == GAME_START || CurrentState == GAME_FRIDGE || CurrentState == GAME_MIXER || CurrentState == GAME_OVEN)) {
        CurrentState = GAME_RESET;
        enteringReset = true;
        KitchenDisplay_ShowMessage("Well, that was a hot mess...Let's give it another shot!");
        ES_Timer_InitTimer(MESSAGE_TIMER, MESSAGE_TIME);
    }

    // Handle game timer events
    if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == GAME_TIMER 
        && (CurrentState == GAME_START || CurrentState == GAME_FRIDGE || CurrentState == GAME_MIXER || CurrentState == GAME_OVEN)) {
        
        // If the user takes too long while playing the game, trigger a reset, and display a message on the kitchen screen
        // Message timer started to give user time to see the message
        if (gameElapsedSeconds >= GAME_TIME_LIMIT_SECONDS - 1u) {
            CurrentState = GAME_RESET;
            enteringReset = true;
            KitchenDisplay_ShowMessage("Even my grand-gobbler trots faster than you!");
            ES_Timer_InitTimer(MESSAGE_TIMER, MESSAGE_TIME);

        // General case: increment elapsed time, display on the kitchen screen, and restart time to track time
        } else {
            gameElapsedSeconds++;
            KitchenDisplay_UpdateGameTimer(gameElapsedSeconds);
            ES_Timer_InitTimer(GAME_TIMER, GAME_TICK_TIME);
        }
    }

    // On entering GAME_RESET, IMMEDIATELY stop gameplay timers and notify all subsystem services to return to their inactive states.
    // Keep MESSAGE_TIMER running so the reset message remains visible.
    if (enteringReset) {
        ES_Timer_StopTimer(INACTIVITY_TIMER);
        ES_Timer_StopTimer(GAME_TIMER);
        ResetSubsystems();
    }

    /*--------------------------- State Machine ----------------------------*/

    switch (CurrentState) {

    // Initial state waiting for user to begin playing
    case GAME_INIT:
        switch (ThisEvent.EventType) {

            case ES_INIT:
                // Display the welcome graphics on the kitchen screen
                WelcomeScreen();
                break;

            case ES_BUTTON:
                
                // Start the introduction sequence when the action button is pressed.
                // MESSAGE_TIMER controls when each introduction message appears.
                if (ThisEvent.EventParam == BUTTON_ACTION) {
                    CurrentState = GAME_START;
                    KitchenDisplay_Init();
                    
                    ES_Timer_InitTimer(MESSAGE_TIMER, MESSAGE_TIME);
                }
                break;

            default:
                break;
        }
        break;

    // User has started the game
    case GAME_START:
        switch (ThisEvent.EventType) {

            case ES_TIMEOUT:

                // Message timer expiration is the trigger to move to the next message in the intro sequence and the fridge state
                if (ThisEvent.EventParam == MESSAGE_TIMER) {
                    
                    // If the introduction sequence isn't finished, display the next message in the sequence
                    if (introIndex < NUM_INTRO_MESSAGES) {
                        KitchenDisplay_ShowMessage(introMessages[introIndex]);

                    // If the introduction sequence has finished, display a fridge icon and a button icon to hint the next step
                    } else {
                        KitchenDisplay_ShowImage(BITMAP_FRIDGE_OPEN);
                        drawButton(LCD_KITCHEN, 430, 170, 15, FRIDGE_BUTTON_COLOR, KITCHEN_BG_COLOR);
                    }

                    introIndex++;

                    // If the introduction sequence isn't finished, set a timer so user has time to read the newly set message
                    if (introIndex <= NUM_INTRO_MESSAGES) {
                        ES_Timer_InitTimer(MESSAGE_TIMER, MESSAGE_TIME);

                    // If the introduction sequence is finished, move to the fridge state
                    } else {

                        // Re-initialize the introduction sequence index and refresh the inactivity timer 
                        introIndex = 0;
                        ES_Timer_InitTimer(INACTIVITY_TIMER, INACTIVE_TIME);

                        // Set the current state to the fridge phase
                        CurrentState = GAME_FRIDGE;

                        // Begin tracking time user is spending on the game and displaying on the kitchen display
                        gameElapsedSeconds = 0;
                        KitchenDisplay_ShowGobbleWatch();
                        ES_Timer_InitTimer(GAME_TIMER, GAME_TICK_TIME);

                        // Post to the fridge subservice that we're beginning the fridge phase
                        ES_Event_t FridgeEvent;
                        FridgeEvent.EventType = ES_MOVE_STATE;
                        FridgeEvent.EventParam = FRIDGE_WAIT_OPEN;
                        PostFridgeService(FridgeEvent);
                    }
                }
                break;

            default:
                break;
        }
        break;

    // User is currently in the fridge phase
    case GAME_FRIDGE:
        switch (ThisEvent.EventType) {

            // Store the ingredient selection and quantity score reported by the fridge service
            case ES_SCORE:
                fridgeScore = ThisEvent.EventParam;
                DB_printf("\rFridge Score: %d\r\n", fridgeScore);
                break;

            case ES_MOVE_STATE:

                // The fridge service signals that ingredient selection is complete
                if (ThisEvent.EventParam == GAME_MIXER) {

                    // Transition to the mixer phase and display a mixer and button icon hint on the kitchen screen
                    CurrentState = GAME_MIXER;
                    KitchenDisplay_ShowImage(BITMAP_MIXER);
                    drawButton(LCD_KITCHEN, 430, 165, 15, MIXER_BUTTON_COLOR, KITCHEN_BG_COLOR);

                    // Post to the mixer subservice that we're beginning the mixer phase
                    ES_Event_t MixerEvent;
                    MixerEvent.EventType = ES_MOVE_STATE;
                    MixerEvent.EventParam = MIXER_WAIT_START;
                    PostMixerService(MixerEvent);

                    // Refresh the inactivity timer while moving states
                    ES_Timer_InitTimer(INACTIVITY_TIMER, INACTIVE_TIME);
                }
                break;

            default:
                break;
        }
        break;

    // User is currently in the mixer phase
    case GAME_MIXER:
        switch (ThisEvent.EventType) {

            case ES_MOVE_STATE:

                // The mixer service signals that mixing is complete
                if (ThisEvent.EventParam == GAME_OVEN) {

                    // Transition to the oven phase and display an oven and button icon hint on the kitchen screen
                    CurrentState = GAME_OVEN;
                    KitchenDisplay_ShowImage(BITMAP_OVEN);
                    drawButton(LCD_KITCHEN, 430, 165, 15, OVEN_BUTTON_COLOR, KITCHEN_BG_COLOR);

                    // Post to the oven subservice that we're beginning the oven phase
                    ES_Event_t OvenEvent;
                    OvenEvent.EventType = ES_MOVE_STATE;
                    OvenEvent.EventParam = OVEN_WAIT_START;
                    PostOvenService(OvenEvent);

                    // Refresh the inactivity timer while moving states
                    ES_Timer_InitTimer(INACTIVITY_TIMER, INACTIVE_TIME);
                }
                break;

            default:
                break;
        }
        break;

    // User is currently in the oven phase
    case GAME_OVEN:
        switch (ThisEvent.EventType) {

            // Store the oven score reported by the oven service and display reactions on the kitchen screen
            case ES_SCORE:
                ovenScore = ThisEvent.EventParam;

                // Game has finished. Stop gameplay timers while the results sequence is displayed.
                ES_Timer_StopTimer(INACTIVITY_TIMER);
                ES_Timer_StopTimer(GAME_TIMER);

                // Display reactions to oven score on the kitchen screen
                switch (ovenScore) {

                    // Oven state: Yellow (undercooked)
                    case 2: 
                        KitchenDisplay_ShowMessage("Hmm...looking pretty gooey in the center there.");
                        break;

                    // Oven state: Green (perfect)
                    case 20:
                        KitchenDisplay_ShowMessage("Sweet feathers! Look at that golden crust!");
                        break;

                    // Oven state: Red (overcooked)
                    case 200:
                        KitchenDisplay_ShowMessage("*sniff*\n\nWHAT HAVE YOU DONE TO MY KITCHEN!");
                }

                // Set a timer so users have time to read the reaction message
                ES_Timer_InitTimer(MESSAGE_TIMER, MESSAGE_TIME);
                break;

            case ES_TIMEOUT:
                
                // User finished reading reaction message, move to results phase, display message to kitchen screen that results are coming
                // Message timer started to give user time to see the message
                if (ThisEvent.EventParam == MESSAGE_TIMER) {
                    CurrentState = GAME_RESULTS;
                    KitchenDisplay_ShowMessage("Well then... time to taste! \n\n*gobble gobble*");

                    ES_Timer_InitTimer(MESSAGE_TIMER, MESSAGE_TIME);

                    // Clear out the timer messages and display "Time to eat!" in it's place
                    LCD_FillRectangle(LCD_KITCHEN, 255, 265, 460, 290, KITCHEN_BG_COLOR);
                    LCD_DrawText(LCD_KITCHEN, 255, 265, 460, 290, "Time to eat!", 0x48c1, KITCHEN_BG_COLOR, 1, LCD_ALIGN_RIGHT);
                }
                break;

            default:
                break;
        }
        break;

    // Game evaluates scores based on user gameplay and provides feedback
    case GAME_RESULTS:
        switch (ThisEvent.EventType) {

            case ES_TIMEOUT:

                // User has finished reading that results are being sent
                if (ThisEvent.EventParam == MESSAGE_TIMER) {

                    // Calculate the score based on the fridge and oven scores
                    uint8_t overallScore = CalculateOverallScore();
                    DB_printf("Fridge: %u, Oven: %u, Overall: %u\r\n", fridgeScore, ovenScore, overallScore);

                    // Display feedback based on scores received and dispense a treat when user did well
                    // Star scores are placed in positions users did well on (ingredient selection, quantity, oven timing)
                    switch (overallScore) {

                        // Bad ingredient, bad quantity, oven yellow
                        case 2:
                            KitchenDisplay_ShowMessage("Score: ---\nOh, that is fowl. You couldn't do anything right!");
                            break;
                        
                        // Bad ingredient, bad quantity, oven green
                        case 20:
                            KitchenDisplay_ShowMessage("Score: --*\nWhat is this horrific mixture? You failed!");
                            break;

                        // Bad ingredient, bad quantity, oven red
                        case 200:
                            KitchenDisplay_ShowMessage("Score: ---\nTAKE THIS TO THE GRAVY-YARD. IT'S DISGUSTING!");
                            break;

                        // Bad ingredient, good quantity, oven yellow
                        case 3:
                            KitchenDisplay_ShowMessage("Score: -*-\nWhat did you put in this..? And it's raw!");
                            break;

                        // Bad ingredient, good quantity, oven green
                        case 21:
                            KitchenDisplay_ShowMessage("Score: -**\nIt's cooked well, but something strange was added?");
                            break;

                        // Bad ingredient, good quantity, oven red
                        case 201:
                            KitchenDisplay_ShowMessage("Score: -*-\nUgh, that turns my gizzard! It tastes like rocks!");
                            break;

                        // Good ingredient, bad quantity, oven yellow
                        case 12:
                            KitchenDisplay_ShowMessage("Score: *--\nIT'S FEATHERING RAW!!!!");
                            break;

                        // Good ingredient, bad quantity, oven green
                        case 30:
                            KitchenDisplay_ShowMessage("Score: *-*\nIt's definitely a pumpkin pie...but the taste is wrong.");
                            break;

                        // Good ingredient, bad quantity, oven red
                        case 210:
                            KitchenDisplay_ShowMessage("Score: *--\nI think you need to consider a different job...");
                            break;

                        // Good ingredient, good quantity, oven yellow
                        case 13:
                            KitchenDisplay_ShowMessage("Score: **-\nNot bad! We can work with this. Take this!");
                            DispenseTreat();
                            break;

                        // Good ingredient, good quantity, oven green
                        case 31:
                            KitchenDisplay_ShowMessage("Score: ***\nAMAZING! This is the best pumpkin pie I've ever had! Take this!");
                            DispenseTreat();
                            break;

                        // Good ingredient, good quantity, oven red
                        case 211:
                            KitchenDisplay_ShowMessage("Score: **-\nWhat a shame... this was almost a wonderful pie.");
                            break;
                    }

                    // Start a timer to display results long enough for treat to dispense
                    ES_Timer_InitTimer(RESULT_TIMER, RESULT_TIME);

                // User has finished reading the result, reset the game
                } else if (ThisEvent.EventParam == RESULT_TIMER) {
                    ResetGame();
                }
                break;

            default:
                break;
        }

        break;

    // Used for interrupted gameplay, normal completion calls ResetGame() directly
    case GAME_RESET:
        switch (ThisEvent.EventType) {

            case ES_TIMEOUT:

                // If a reset message was displayed and time out trigger a reset
                if (ThisEvent.EventParam == MESSAGE_TIMER) {
                    ResetGame();
                }
                break;

            default:
                break;
        }
        break;

    }

    return ReturnEvent;
}

/*---------------------------- Private Helpers ----------------------------*/
/****************************************************************************
 Function
   CalculateOverallScore

 Returns
   uint8_t: Combined score representing ingredient selection,
            ingredient quantities, and oven timing

 Description
   Combines the scores reported by FridgeService and OvenService.

   Fridge score:
     +10 = Correct ingredient selection
      +1 = Correct ingredient quantities

   Oven score:
      +2 = Undercooked
     +20 = Perfectly cooked
    +200 = Overcooked

   Each possible combination produces a unique overall score,
   which is used to select the appropriate game result message.
****************************************************************************/
static uint8_t CalculateOverallScore(void) {
    return fridgeScore + ovenScore;
}

/****************************************************************************
 Function
   ResetGame

 Description
   Stops all game timers and broadcasts a reset event to the
   subsystem services.

   Clears the introduction index, scores, and elapsed game time,
   then returns the main state machine to GAME_INIT.

   Posts ES_INIT to redisplay the welcome screen.
****************************************************************************/
static void ResetGame(void) {

    // Stop any remaining main game timers
    ES_Timer_StopTimer(INACTIVITY_TIMER);
    ES_Timer_StopTimer(MESSAGE_TIMER);
    ES_Timer_StopTimer(RESULT_TIMER);
    ES_Timer_StopTimer(GAME_TIMER);

    // Reset all sub-services
    ResetSubsystems();

    // Reset all game parameters
    introIndex = 0;
    fridgeScore = 0;
    ovenScore = 0;
    gameElapsedSeconds = 0;

    // Return to initial game state and display the welcome screen
    CurrentState = GAME_INIT;

    ES_Event_t InitEvent;
    InitEvent.EventType = ES_INIT;
    InitEvent.EventParam = 0;
    PostGameService(InitEvent);
}

/****************************************************************************
 Function
   ResetSubsystems

 Description
   Broadcasts ES_MOVE_STATE with EventParam = 0 to all subsystem
   services through ES_PostList00.

   Each subsystem interprets this event as a command to return
   to its inactive state.

 Notes
   Called immediately when gameplay is interrupted and again
   during final game cleanup. Subsystem reset handlers should
   safely support repeated reset requests.
****************************************************************************/
static void ResetSubsystems(void) {
    ES_Event_t ResetEvent;
    ResetEvent.EventType = ES_MOVE_STATE;
    ResetEvent.EventParam = 0;
    ES_PostList00(ResetEvent);
}

/****************************************************************************
 Function
   DispenseTreat

 Description
   Posts ES_TREAT_DISPENSE to TreatService to activate the
   treat dispenser for appropriate game results.
****************************************************************************/
static void DispenseTreat(void) {
    ES_Event_t TreatEvent;
    TreatEvent.EventType = ES_TREAT_DISPENSE;
    TreatEvent.EventParam = 0;
    PostTreatService(TreatEvent);
}

/*------------------------------ End of file ------------------------------*/

