/****************************************************************************
 Module
   GameService.c

 Description
   This is the main game service for the ME218A Project

 Notes

 History
 When           Who     What/Why
 -------------- ---     --------
 11/14/26.      MS      Start coding
****************************************************************************/
/*----------------------------- Include Files -----------------------------*/
// This module
#include "../ProjectHeaders/GameService.h"
#include "../ProjectHeaders/FridgeService.h"
#include "../ProjectHeaders/MixerService.h"
#include "../ProjectHeaders/OvenService.h"
#include "../ProjectHeaders/TreatService.h"

// Hardware
#include <xc.h>

// Event & Services Framework
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "ES_DeferRecall.h"
#include "terminal.h"
#include "dbprintf.h"
#include "../KitchenDisplay.h"
#include "../Button_HAL.h"

/*----------------------------- Module Defines ----------------------------*/
#define INACTIVE_TIME 20000 // 20 seconds
#define MESSAGE_TIME 3000 // 3.5 seconds
#define RESULT_TIME 4000
#define NUM_INTRO_MESSAGES 4
#define KITCHEN_BG_COLOR 0xF52B
#define GAME_TICK_TIME 1000u

/*---------------------------- Module Variables ---------------------------*/
//module level Priority variable
static uint8_t MyPriority;
static GameState_t CurrentState;
static uint8_t introIndex;
static uint8_t fridgeScore;
static uint8_t ovenScore;
static uint8_t overallScore;
static uint32_t gameElapsedSeconds = 0;

static const char *IntroMessages[NUM_INTRO_MESSAGES] = {
    "Ahh.. Gorbon Gabsey sent me a new chef? Good gravy... Well, let's see what you can do!",
    "Today, we'll be making...\n...\n...\n... PUMPKIN PIE!",
    "I'll show you hints for each step, but don't expect me to hold your wing.",
    "Now, let's get cooking! Chop chop!"
};

static uint8_t calculateScores(void);
static void ResetGame(void);
static void dispenseTreat(void);

/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
     InitGameService

 Parameters
     uint8_t : the priorty of this service

 Returns
     bool, false if error in initialization, true otherwise

 Description
     Saves away the priority, and does any
     other required initialization for this service
****************************************************************************/
bool InitGameService(uint8_t Priority) {
  ES_Event_t ThisEvent;

  MyPriority = Priority;
  CurrentState = GAME_INIT;
  introIndex = 0;
  fridgeScore = 0;
  ovenScore = 0;
  overallScore = 0;
  gameElapsedSeconds = 0;

  clrScrn();
  DB_printf( "\rGame Initialization!\r\n");

  // post the initial transition event
  ThisEvent.EventType = ES_INIT;
  return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
     PostGameService

 Parameters
     ES_Event ThisEvent ,the event to post to the queue

 Returns
     bool false if the Enqueue operation failed, true otherwise

 Description
     Posts an event to this state machine's queue
****************************************************************************/
bool PostGameService(ES_Event_t ThisEvent) {
  return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
    RunGameService

 Parameters
   ES_Event : the event to process

 Returns
   ES_Event, ES_NO_EVENT if no error ES_ERROR otherwise
****************************************************************************/
ES_Event_t RunGameService(ES_Event_t ThisEvent) {
    ES_Event_t ReturnEvent;
    ReturnEvent.EventType = ES_NO_EVENT; // assume no errors
    bool enteringReset = false;

    // every user input during the game will refresh the inactivity timer
    if ((ThisEvent.EventType == ES_BUTTON || ThisEvent.EventType == ES_JOYSTICK || ThisEvent.EventType == ES_USER_ACTIVITY) 
        && (CurrentState == GAME_FRIDGE || CurrentState == GAME_MIXER || CurrentState == GAME_OVEN)) {
        ES_Timer_InitTimer(INACTIVITY_TIMER, INACTIVE_TIME);
    }

    // if the inactivity timer times out at any game state, reset the game and display inactivity message to alert user
    if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == INACTIVITY_TIMER && (CurrentState == GAME_FRIDGE || CurrentState == GAME_MIXER || CurrentState == GAME_OVEN)) {
        CurrentState = GAME_RESET;
        enteringReset = true;
        KitchenDisplay_ShowInactiveMessage();
        ES_Timer_InitTimer(MESSAGE_TIMER, MESSAGE_TIME);
    }

    // if the user presses the reset button at any game state, reset the game and display the reset message and alert user
    if (ThisEvent.EventType == ES_BUTTON && ThisEvent.EventParam == BUTTON_RESET && (CurrentState == GAME_START || CurrentState == GAME_FRIDGE || CurrentState == GAME_MIXER || CurrentState == GAME_OVEN)) {
        CurrentState = GAME_RESET;
        enteringReset = true;
        KitchenDisplay_ShowMessage("Well, that was a hot mess...Let's give it another shot!");
        ES_Timer_InitTimer(MESSAGE_TIMER, MESSAGE_TIME);
    }

    // Handle game timer timeouts in all states except game results/reset
    if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == GAME_TIMER &&
        (CurrentState == GAME_START || CurrentState == GAME_FRIDGE || CurrentState == GAME_MIXER || CurrentState == GAME_OVEN)) {
        gameElapsedSeconds++;
        KitchenDisplay_UpdateGameTimer(gameElapsedSeconds);
        ES_Timer_InitTimer(GAME_TIMER, GAME_TICK_TIME);
    }

    if (gameElapsedSeconds == 99) {
        CurrentState = GAME_RESET;
        enteringReset = true;
        KitchenDisplay_ShowMessage("Even my grand-gobbler trots faster than you!");
        ES_Timer_InitTimer(MESSAGE_TIMER, MESSAGE_TIME);
    }

    // after getting command to reset immediately post to sub-state machines to return to inactive state
    if (enteringReset) {
        ES_Timer_StopTimer(INACTIVITY_TIMER);
        ES_Timer_StopTimer(GAME_TIMER);

        ES_Event_t ResetEvent;
        ResetEvent.EventType = ES_MOVE_STATE;
        ResetEvent.EventParam = 0;
        ES_PostList00(ResetEvent);
    }

    switch (CurrentState) {
    case GAME_INIT:
        switch (ThisEvent.EventType) {

            case ES_INIT:
                // display welcome screen
                WelcomeScreen();
                break;

            case ES_BUTTON:
                // pressed start, begin game with intro sequence and start inactivity timer
                if (ThisEvent.EventParam == BUTTON_ACTION) {
                    CurrentState = GAME_START;
                    KitchenDisplay_Init();
                    
                    ES_Timer_InitTimer(MESSAGE_TIMER, MESSAGE_TIME);
                    break;
                }

            default:
                break;
        }

        break;

    case GAME_START:
        switch (ThisEvent.EventType) {

            case ES_TIMEOUT:

                if (ThisEvent.EventParam == MESSAGE_TIMER) {
                    // display intro message
                    if (introIndex < NUM_INTRO_MESSAGES) {
                        KitchenDisplay_ShowMessage(IntroMessages[introIndex]);
                    // when intro message finishes, display the fridge hint
                    } else {
                        KitchenDisplay_ShowImage(BITMAP_FRIDGE_OPEN);
                        drawButton(LCD_KITCHEN, 430, 170, 15, 0xf652, KITCHEN_BG_COLOR);
                    }
                    introIndex++;

                    // Keep displaying messages until finished the sequence and move to fridge state
                    if (introIndex <= NUM_INTRO_MESSAGES) {
                        ES_Timer_InitTimer(MESSAGE_TIMER, MESSAGE_TIME);
                    } else {
                        introIndex = 0;
                        ES_Timer_InitTimer(INACTIVITY_TIMER, INACTIVE_TIME);
                        CurrentState = GAME_FRIDGE;

                        // track time
                        gameElapsedSeconds = 0;
                        KitchenDisplay_ShowGobbleWatch();
                        ES_Timer_InitTimer(GAME_TIMER, GAME_TICK_TIME);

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

    case GAME_FRIDGE:
        switch (ThisEvent.EventType) {

            case ES_SCORE:
                fridgeScore = ThisEvent.EventParam;
                DB_printf("\rFridge Score: %d\r\n", fridgeScore);
            break;

            case ES_MOVE_STATE:
                if (ThisEvent.EventParam == GAME_MIXER) {

                    // Move to Mixer State
                    CurrentState = GAME_MIXER;
                    KitchenDisplay_ShowImage(BITMAP_MIXER);
                    // Draw button to show which button controls mixer
                    drawButton(LCD_KITCHEN, 430, 165, 15, 0x7041, KITCHEN_BG_COLOR);

                    // Active mixer substate
                    ES_Event_t MixerEvent;
                    MixerEvent.EventType = ES_MOVE_STATE;
                    MixerEvent.EventParam = MIXER_WAIT_START;
                    PostMixerService(MixerEvent);

                    // Restart inactivity timer
                    ES_Timer_InitTimer(INACTIVITY_TIMER, INACTIVE_TIME);
                }
                break;

            default:
                break;
        }

        break;

    case GAME_MIXER:
        switch (ThisEvent.EventType) {

            case ES_MOVE_STATE:
                if (ThisEvent.EventParam == GAME_OVEN) {

                    // Move to Oven State
                    CurrentState = GAME_OVEN;
                    KitchenDisplay_ShowImage(BITMAP_OVEN);
                    drawButton(LCD_KITCHEN, 430, 165, 15, 0xfcc0, KITCHEN_BG_COLOR);

                    // Activate oven state machine
                    ES_Event_t OvenEvent;
                    OvenEvent.EventType = ES_MOVE_STATE;
                    OvenEvent.EventParam = OVEN_WAIT_START;
                    PostOvenService(OvenEvent);

                    // Restart inactivity timer
                    ES_Timer_InitTimer(INACTIVITY_TIMER, INACTIVE_TIME);
                }
                break;

            default:
                break;
        }

        break;

    case GAME_OVEN:
        switch (ThisEvent.EventType) {

            case ES_SCORE:
                ovenScore = ThisEvent.EventParam;

                // Oven has finished, stop inactivity and game timer
                ES_Timer_StopTimer(INACTIVITY_TIMER);
                ES_Timer_StopTimer(GAME_TIMER);

                // Display reactions based on oven score
                switch (ovenScore) {
                    case 2: 
                        KitchenDisplay_ShowMessage("Hmm...looking pretty gooey in the center there.");
                        break;
                    case 20:
                        KitchenDisplay_ShowMessage("Sweet feathers! Look at that golden crust!");
                        break;
                    case 200:
                        KitchenDisplay_ShowMessage("*sniff*\n\nWHAT HAVE YOU DONE TO MY KITCHEN!");
                }

                ES_Timer_InitTimer(MESSAGE_TIMER, MESSAGE_TIME);
                break;

            case ES_TIMEOUT:
                // After displaying reaction, post to finish oven state
                if (ThisEvent.EventParam == MESSAGE_TIMER) {
                    ES_Event_t OvenEvent;
                    OvenEvent.EventType = ES_MOVE_STATE;
                    OvenEvent.EventParam = GAME_RESULTS;
                    PostGameService(OvenEvent);
                }
                break;

            case ES_MOVE_STATE:

                // move to results state
                if (ThisEvent.EventParam == GAME_RESULTS) {
                    CurrentState = GAME_RESULTS;
                    KitchenDisplay_ShowMessage("Well then... time to taste! \n\n*gobble gobble*");
                    ES_Timer_InitTimer(MESSAGE_TIMER, MESSAGE_TIME);
                    LCD_FillRectangle(LCD_KITCHEN, 255, 265, 460, 290, KITCHEN_BG_COLOR);

                    LCD_DrawText(LCD_KITCHEN, 255, 265, 460, 290, "Time to eat!", 0x48c1, KITCHEN_BG_COLOR, 1, LCD_ALIGN_RIGHT);
                }
                break;

            default:
                break;
        }

        break;

    case GAME_RESULTS:
        switch (ThisEvent.EventType) {

            case ES_TIMEOUT:
                if (ThisEvent.EventParam == MESSAGE_TIMER) {
                    overallScore = calculateScores();

                    DB_printf("Fridge: %u, Oven: %u, Overall: %u\r\n", fridgeScore, ovenScore, overallScore);
                    switch (overallScore) {
                        // bad ingredient, bad quantity, oven yellow
                        case 2:
                            KitchenDisplay_ShowMessage("Score: ---\nOh, that is fowl. You couldn't do anything right!");
                            break;
                        
                        // bad ingredient, bad quantity, oven green
                        case 20:
                            KitchenDisplay_ShowMessage("Score: --*\nWhat is this horrific mixture? You failed!");
                            break;

                        // bad ingredient, bad quantity, oven red
                        case 200:
                            KitchenDisplay_ShowMessage("Score: ---\nTAKE THIS TO THE GRAVY-YARD. IT'S DISGUSTING!");
                            break;

                        // bad ingredient, good quantity, oven yellow
                        case 3:
                            KitchenDisplay_ShowMessage("Score: -*-\nWhat did you put in this..? And it's raw!");
                            break;

                        // bad ingredient, good quanitity, oven green
                        case 21:
                            KitchenDisplay_ShowMessage("Score: -**\nIt's cooked well, but added something strange?");
                            break;

                        // bad ingredient, good quanitity, oven red
                        case 201:
                            KitchenDisplay_ShowMessage("Score: -*-\nUgh, that turns my gizzard! It tastes like rocks!");
                            break;

                        // good ingredient, bad quanitity, oven yellow
                        case 12:
                            KitchenDisplay_ShowMessage("Score: *--\nIT'S FEATHERING RAW!!!!");
                            break;

                        // good ingredient, bad quanitity, oven green
                        case 30:
                            KitchenDisplay_ShowMessage("Score: *-*\nIt's definitely a pumpkin pie...but the taste is wrong.");
                            break;

                        // good ingredient, bad quanitity, oven red
                        case 210:
                            KitchenDisplay_ShowMessage("Score: *--\nI think you need to consider a different job...");
                            break;

                        // good ingredient, good quanitity, oven yellow
                        case 13:
                            KitchenDisplay_ShowMessage("Score: **-\nNot bad! We can work with this. Take this!");
                            dispenseTreat();
                            break;

                        // good ingredient, good quanitity, oven green
                        case 31:
                            KitchenDisplay_ShowMessage("Score: ***\nAMAZING! This is the best pumpkin pie I've ever had! Take this!");
                            dispenseTreat();
                            break;

                        // good ingredient, good quanitity, oven red
                        case 211:
                            KitchenDisplay_ShowMessage("Score: **-\nWhat a shame... this was almost a wonderful pie.");
                            break;
                    }
                    ES_Timer_InitTimer(RESULT_TIMER, RESULT_TIME);

                } else if (ThisEvent.EventParam == RESULT_TIMER) {
                    ResetGame();
                }
                break;

            default:
                break;
        }

        break;

    // resetting the game
    case GAME_RESET:
        switch (ThisEvent.EventType) {

            case ES_TIMEOUT:

                // After reset message finishes, return to initial game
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

static uint8_t calculateScores(void) {
    return fridgeScore + ovenScore;
}


/****************************************************************************
 Function
   ResetGame

 Description
   Resets all game parameters, timers, and subsystems
   before returning to the welcome screen
****************************************************************************/
static void ResetGame(void) {

    // Stop any remaining main game timers
    ES_Timer_StopTimer(INACTIVITY_TIMER);
    ES_Timer_StopTimer(MESSAGE_TIMER);
    ES_Timer_StopTimer(RESULT_TIMER);
    ES_Timer_StopTimer(GAME_TIMER);

    // Reset all subsystem state machines
    ES_Event_t ResetEvent;
    ResetEvent.EventType = ES_MOVE_STATE;
    ResetEvent.EventParam = 0;
    ES_PostList00(ResetEvent);

    // Reset all game parameters
    introIndex = 0;
    fridgeScore = 0;
    ovenScore = 0;
    overallScore = 0;
    gameElapsedSeconds = 0;

    // Return to initial game state
    CurrentState = GAME_INIT;

    // Display welcome screen again
    ES_Event_t InitEvent;
    InitEvent.EventType = ES_INIT;
    InitEvent.EventParam = 0;
    PostGameService(InitEvent);
}

static void dispenseTreat(void) {
    // Tell treat dispenser to dispense a treat
    ES_Event_t TreatEvent;
    TreatEvent.EventType = ES_TREAT_DISPENSE;
    TreatEvent.EventParam = 0;
    PostTreatService(TreatEvent);
}

/*------------------------------ End of file ------------------------------*/

