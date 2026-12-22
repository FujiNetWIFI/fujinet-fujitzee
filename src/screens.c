#include <stdlib.h>
#include "stateclient.h"
#include "screens.h"
#include "misc.h"
#include "gamelogic.h"

#include "platform-specific/graphics.h"
#include "platform-specific/input.h"
#include "platform-specific/util.h"
#include "platform-specific/sound.h"
#include <string.h>

#define PLAYER_NAME_MAX 8
#define PLAYER_BOX_TOP 13
#define REMOVE_PLAYER_KEY '/'
#define INGAME_MENU_X WIDTH/2-8

// The table list draws the selected table in the normal style and the others
// in the alternate one. A platform whose alternate style is reverse video
// (the H89) turns that around.
#ifndef LOBBY_SEL_TEXT
#define LOBBY_SEL_TEXT drawText
#define LOBBY_UNSEL_TEXT drawTextAlt
#endif

// Server names are mixed case, which the alternate style splits up on some
// platforms (see gamelogic.c)
#ifndef CENTER_SERVER_TEXT
#define CENTER_SERVER_TEXT centerTextAlt
#endif

// A screen narrower than 32 columns (the C1P's 24) defines NARROW_SCREEN and
// HELP_NARROW for shorter texts, and these: the name box's top row, the
// in-game menu's first item's row, the table list's width, its cursor's
// column and the text that clears its message row.
#ifndef NAME_BOX_ROW
#define NAME_BOX_ROW 10
#endif
#ifndef TABLE_W
#define TABLE_W 26
#endif
#ifndef TABLE_REFRESH_TEXT
#define TABLE_REFRESH_TEXT "      refreshing game list..      "
#endif

char query[20] = "";
bool inBorderedScreen=false, prevBorderedScreen=false, savedScreen=false;


bool saveScreen() {
  prevBorderedScreen=inBorderedScreen;
  return savedScreen = saveScreenBuffer();
}

bool restoreScreen() {
  if (savedScreen) {
    savedScreen=false;
    inBorderedScreen=prevBorderedScreen;
    restoreScreenBuffer();
    return true;
  }
  return false;
}

void resetScreenNoBorder() {
  inBorderedScreen=false;
  resetScreen(inBorderedScreen);
}

/// @brief Convenience function to reset screen and draw border
void resetScreenWithBorder() {
  
  resetScreen(inBorderedScreen);
  
  if (!inBorderedScreen) {
    // Draw dice corners
    drawDie(0,0,1, 0,0);
    //drawDie(0,HEIGHT/2-2,"5", 0);
    drawDie(0,HEIGHT-3,3, 0,0);

    drawDie(WIDTH-3,0,2, 0,0);
    //drawDie(WIDTH-3,HEIGHT/2-2,"6", 0);
    drawDie(WIDTH-3,HEIGHT-3,4, 0,0);
    inBorderedScreen=true;
  }
}

// Draws a help line and advances the row; keeps showHelpScreen's code compact.
static unsigned char hy;
// HELP_LEFT moves the 40 column help text right, to centre it on a wider
// screen.
#ifdef HELP_LEFT
static void helpLn(unsigned char x, char *s) { drawTextAlt(x + HELP_LEFT, ++hy, s); }
#else
static void helpLn(unsigned char x, char *s) { drawTextAlt(x, ++hy, s); }
#endif

/// @brief Shows information about the game
void showHelpScreen() {
  resetScreenWithBorder();

  drawTextAlt(WIDTH/2-10,1,"how to play fujiTZEE");
  drawLine(WIDTH/2-10,2,20);
  hy=3;

#ifdef ONLINE_HELP
  hy+=8;centerTextAlt(hy, "ONLINE HELP FOR cOcO");
  hy+=2;centerText(hy, "is coming soon..");
#else

  #ifdef HELP_NARROW
                //123456789012345678901234
  helpLn(1, "TAKE TURNS ROLLING");
  helpLn(1, "DICE UP TO three TIMES");
  helpLn(1, "A turn TO MAKE COMBOS");
  helpLn(1, "LIKE A set, full house");
  helpLn(1, "OR run.");
  hy++;
  helpLn(1, "score A COMBO TO EARN");
  helpLn(1, "POINTS EACH turn.");
  helpLn(1, "PLAY 13 ROUNDS UNTIL");
  helpLn(1, "THE SHEET IS FILLED.");
  helpLn(1, "TOP score WINS!");
  hy++;
  centerTextAlt(++hy, "turn steps");
  helpLn(3, "1. keep ANY DICE");
  helpLn(3, "2. roll FOR NEW DICE");
  helpLn(3, "3. REPEAT 1-2");
  helpLn(3, "4. CHOOSE A score");
  centerStatusText("any KEY FOR score INFO");
  #elif WIDTH < 40
                //12345678901234567890123456789012
  helpLn(2, "TAKE TURNS ROLLING DICE");
  helpLn(2, "UP TO three TIMES A turn");
  helpLn(2, "TO MAKE COMBOS LIKE A set,");
  helpLn(2, "full house OR run.");
  hy++;
  helpLn(2, "score A COMBO TO EARN");
  helpLn(2, "POINTS EACH turn.");
  hy++;
  helpLn(2, "PLAY 13 ROUNDS UNTIL THE");
  helpLn(2, "SCORESHEET IS FILLED.");
  helpLn(2, "TOP score WINS!");
  hy+=2;
  centerTextAlt(hy, "turn steps");
  hy++;
  helpLn(6, "1. keep ANY DICE");
  helpLn(6, "2. roll FOR NEW DICE");
  helpLn(6, "3. REPEAT 1-2");
  helpLn(6, "4. CHOOSE A score");
  centerStatusText("any KEY FOR score INFO");
  #else
                     //1234567890123456789012345678901234567890
  helpLn(3, "TAKE TURNS ROLLING DICE UP TO three");
  helpLn(3, "TIMES PER turn TO GET COMBINATIONS");
  helpLn(3, "LIKE A set, full house, OR run.");
  hy++;
  helpLn(3, "score YOUR COMBO TO EARN POINTS.");
  hy++;
  helpLn(3, "PLAY CONTINUES FOR 13 ROUNDS UNTIL");
  helpLn(3, "THE SCORESHEET IS FILLED.");
  hy++;
  helpLn(3, "THE PLAYER WITH THE highest TOTAL");
  helpLn(3, "SCORE WINS THE GAME!");
  hy+=2;
  centerTextAlt(hy, "turn steps");
  hy++;
  helpLn(7, "1. SELECT ANY DICE TO keep");
  helpLn(7, "2. roll TO GET NEW DICE");
  helpLn(7, "3. YOU MAY REPEAT STEPS 1-2");
  helpLn(7, "4. CHOOSE YOUR score");
  centerStatusText("PRESS ANY KEY FOR score INFO");
  #endif

  clearCommonInput();
  cgetc();

  resetScreenWithBorder();
  drawTextAlt(WIDTH/2-9,1,"scoring your rolls");
  drawLine(WIDTH/2-9,2,18);

  #ifdef HELP_NARROW
  hy=4;centerTextAlt(hy, "upper scores");
  hy++;drawText(2,hy, "add dice matching the");
  hy++;drawText(2,hy, "number rolled.");
  hy+=2;centerTextAlt(hy, "upper bonus");
  helpLn(1, "63+ IN UPPER SCORES A");
  helpLn(1, "bonus OF 35 POINTS.");
  hy+=2;centerTextAlt(hy, "bottom scores");
  hy++;
  helpLn(1, "set   - x OF A KIND");
  helpLn(1, "house - FULL HOUSE");
  helpLn(1, "run   - RUN, EG 12345");
  helpLn(1, "count - ADD ALL DICE");
  helpLn(1, "      - 5 OF A KIND");
  drawFujitzee(1,hy);
  #elif WIDTH < 40
  hy=4;centerTextAlt(hy, "upper scores");
  hy+=2;drawText(2,hy, "add dice matching the");
  hy++;drawText(2,hy, "number rolled.");
  hy+=2;centerTextAlt(hy, "upper bonus");
  hy++;
  helpLn(2, "63+ IN UPPER SCORES A");
  helpLn(2, "bonus OF 35 POINTS.");
  hy+=2;centerTextAlt(hy, "bottom scores");
  hy++;
  helpLn(2, "set   - x OF A KIND");
  helpLn(2, "house - FULL HOUSE");
  helpLn(2, "run   - RUN, EG 12345");
  helpLn(2, "count - ADD ALL DICE");
  helpLn(2, "      - 5 OF A KIND");
  drawFujitzee(2,hy);
  #else
  hy=4;centerTextAlt(hy, "upper scores");
#ifdef HELP_LEFT
  hy+=2;drawText(5+HELP_LEFT,hy, "total all dice that match the");
  hy++;drawText(5+HELP_LEFT,hy, "number");
#else
  hy+=2;drawText(5,hy, "total all dice that match the");
  hy++;drawText(5,hy, "number");
#endif
  hy+=2;centerTextAlt(hy, "upper bonus");
  hy++;
  helpLn(5, "IF UPPER TOTAL IS 63 OR HIGHER");
  helpLn(5, "YOU SCORE A bonus 35 POINTS");
  hy+=3;centerTextAlt(hy, "bottom scores");
  hy++;
  helpLn(4, "set   - x OF A KIND - ADD ALL DICE");
  helpLn(4, "house - FULL HOUSE - SET OF 2 AND 3");
  helpLn(4, "run   - RUN OF x - EXAMPLE 12345");
  helpLn(4, "count - SCORE TOTAL OF ALL DICE");
  helpLn(4, "      - 5 OF A KIND");
#ifdef HELP_LEFT
  drawFujitzee(4+HELP_LEFT,hy);
#else
  drawFujitzee(4,hy);
#endif
  #endif
#endif

  centerStatusText("press any key to close");

  clearCommonInput();
  cgetc();
}

/// @brief Action called in Welcome Screen to check if a server name is stored in an app key
void welcomeActionVerifyServerDetails() {
  // Read server endpoint into server and query
  read_appkey(AK_LOBBY_CREATOR_ID,  AK_LOBBY_APP_ID, AK_LOBBY_KEY_SERVER, tempBuffer);
  
  i=strlen(tempBuffer);
  if (i) {
  
    // Split "server?query" into separate variables  
    while(--i) {
      if (tempBuffer[i]=='?') {
        strcpy(query, tempBuffer+i);
        tempBuffer[i]=0;
        strcpy(serverEndpoint, tempBuffer);
        break;
      }
    }
  }
}

void drawLogo(uint8_t x, uint8_t y)
{
  drawBox(x,y,8,1);
  drawTextAlt(x+1,y+1,"fujiTZEE");
}


#ifndef SINGLE_LOCAL_PLAYER
void showPlayerGroupScreen() {
  static bool redrawScreen;
  
  clearCommonInput();
  redrawScreen = true;

  while (input.key != KEY_ESCAPE) {

    if (redrawScreen) {
      redrawScreen=false;
      resetScreenWithBorder();
      drawBox(WIDTH/2-10,0,18,1);
      drawTextAlt(WIDTH/2-9,1,"LOCAL PLAYER SETUP");
      
#ifdef NARROW_SCREEN
      centerText(5,"up to 4 players can");
      centerText(6,"play on one system,");
      centerText(7,"sharing controls");
#else
      centerText(5,"up to 4 players can play on");
      centerText(7,"one system, sharing controls");
#endif

      centerTextAlt(10,"PRESS 1-4 TO EDIT PLAYER");

      drawBox(WIDTH/2-8,PLAYER_BOX_TOP,14,2+prefs.localPlayerCount + (prefs.localPlayerCount<4 ? 2:0));
      for(i=0;i<prefs.localPlayerCount;i++) {
        itoa(i+1,tempBuffer, 10);
        drawText(WIDTH/2-6,PLAYER_BOX_TOP+2+i, tempBuffer);
        drawTextAlt(WIDTH/2-5,PLAYER_BOX_TOP+2+i,":");
        drawTextAlt(WIDTH/2-4,PLAYER_BOX_TOP+2+i,prefs.localPlayer[i].name);
      }

      if (prefs.localPlayerCount<4) 
        drawTextAlt(WIDTH/2-6,PLAYER_BOX_TOP+3+i, "A:add player");
  
      centerTextAlt(HEIGHT-1,"press " ESCAPE " to close");
    }

    // Edit player by number
    if (input.key >= '1' && input.key <= '4') {
      i = input.key-'0';
      if (i<=prefs.localPlayerCount) {
        showPlayerNameScreen(i);
        redrawScreen = true;
      } else {
        soundRelease();
      } 
    }

    // Add new player
    if (input.key == 'a' || input.key == 'A') {
      if (prefs.localPlayerCount<4) {
        // Make sure new name is empty
        memset(&prefs.localPlayer[prefs.localPlayerCount],0,9);
        prefs.localPlayerCount++;
        showPlayerNameScreen(prefs.localPlayerCount);
        redrawScreen = true;
        
      } else {
        soundRelease();
      }
    }

    readCommonInput();
  }
  
}
#endif /* SINGLE_LOCAL_PLAYER */

void showPlayerNameScreen(uint8_t p) {
  static char* playerName;
  static bool canDelete, canCancel, duplicateNames;

  for (i=PLAYER_BOX_TOP;i<PLAYER_BOX_TOP+10;i++)
    drawSpace(WIDTH/2-8,i,16);

  resetScreenWithBorder();

  canDelete = prefs.localPlayerCount>1;

  if (p>0) {
    strcpy(tempBuffer,"player ");
    itoa(p,tempBuffer+7, 10);
    centerTextAlt(5,tempBuffer);
    p--;
    canCancel=true;
  } else {
    // First load of game
    tempBuffer[0]=p=canCancel=0;
    centerTextAlt(4, "WELCOME TO fujiTZEE!");
  }

  centerText(7, "enter your name:");
  centerText(15,  "your name must be");
  centerText(16,  "at least 2 letters.");

  if (canDelete) {
#ifdef NARROW_SCREEN
    centerTextAlt(20,"PRESS / TO REMOVE");
#else
    centerTextAlt(20,"to REMOVE player, press  ");
    drawText(WIDTH/2+12,20,"/"); 
#endif
  }
  
  drawBox(WIDTH/2-5,NAME_BOX_ROW,PLAYER_NAME_MAX+1,1);

  // Copy name to local buffer in case 
  playerName=prefs.localPlayer[p].name;
  strcpy(tempBuffer, playerName);
  
  resetInputField();
  clearCommonInput();
#ifdef ON_SCREEN_KEYBOARD
  // No keyboard: the platform draws a letter grid and types from it through
  // kbhit()/cgetc(), so inputFieldCycle() below works unchanged.
  oskOpen();
#endif
  while (true) {

    while (!inputFieldCycle(WIDTH/2-4, NAME_BOX_ROW+1, PLAYER_NAME_MAX, tempBuffer)) {

      // Check if we are deleting this player (hitting / or cancelling a new player)
      if (canDelete && (
          input.key == REMOVE_PLAYER_KEY || 
          (input.key == KEY_ESCAPE && strlen(playerName)==0))
        ) {
        
        // Clear this player's name
        memset(playerName,0,9);

        // Shuffle downward player to take place if available
        for (i=p+1;i<prefs.localPlayerCount;i++) {
          strcpy(prefs.localPlayer[i-1].name, prefs.localPlayer[i].name);
          memset(prefs.localPlayer[i].name,0,9);
        }
        prefs.localPlayerCount--;
        break;
      } else if (input.key == KEY_ESCAPE) {
        // Cancel editing
        break;
      }
    }

    if (input.key != KEY_RETURN) {
      break;
    }

    // Remove trailing space
    while (tempBuffer[strlen(tempBuffer)-1]==' ') {
      tempBuffer[strlen(tempBuffer)-1]=0;
    }

    // If length < 2, keep editing
    if (strlen(tempBuffer)<2)
      continue;

    // Check if new name already exists
    duplicateNames=false;
    for(i=0;i<prefs.localPlayerCount;i++) {
      if (i != p && strcmp(tempBuffer, prefs.localPlayer[i].name)==0) {
#ifdef NARROW_SCREEN
        centerTextAlt(13,  "that name is taken!");
#else
        centerTextAlt(13,  "that name already exists!");
#endif
        soundRelease();
        duplicateNames=true;
        break;
      }
    }
    if (!duplicateNames) {
      break;
    }

  }

  // reset input field in case we broke early from the input loop (remove, cancel)
  resetInputField();
#ifdef ON_SCREEN_KEYBOARD
  oskClose();
#endif

  if (input.key != KEY_ESCAPE) {
    
    // Copy from the temp buffer to the player name (if not deleting)
    if (input.key != REMOVE_PLAYER_KEY) {
      strcpy(playerName, tempBuffer);
    }

    // If player 1, write out to the main user app key
    if (p==0) {
      write_appkey(AK_LOBBY_CREATOR_ID,  AK_LOBBY_APP_ID, AK_LOBBY_KEY_USERNAME,strlen(playerName), playerName);
    }

    // Save prefs, as other local player names are stored there
    savePrefs();
  }
}

/// @brief Action called in Welcome Screen to verify player has a name
void welcomeActionVerifyPlayerName() {
  static char *playerName;
  playerName = prefs.localPlayer[0].name;

  // Read player's name from app key
  read_appkey(AK_LOBBY_CREATOR_ID,  AK_LOBBY_APP_ID, AK_LOBBY_KEY_USERNAME, tempBuffer);
  tempBuffer[8]=0;
  strcpy(playerName,tempBuffer);

  // Capture username if player didn't come in from the lobby
  if (!playerName[0]) {
    showPlayerNameScreen(0);
  } 

  // Convert to lowercase
  while (*playerName) {
    if (*playerName>=65 && *playerName<=90)
      *playerName+=32;
    playerName++;
  }
}

/// @brief Shows the Welcome Screen with Logo. Asks player's name
void showWelcomeScreen() {

  // CoCo 3 loads prefs in main() before the color prompt; re-reading here would
  // clobber the not-yet-saved choice.
#ifndef COCO3
  loadPrefs();
#endif

  // Retrieve the main player's name
  welcomeActionVerifyPlayerName();
  
  // Parse server url from app key if present 
  welcomeActionVerifyServerDetails();

  // If first run, show the help screen
  if (!prefs.seenHelp) {
    prefs.seenHelp=true;
    savePrefs();
    #ifndef ONLINE_HELP
    showHelpScreen();
    #endif
  }
#ifdef COCO3
  else {
    savePrefs(); // persist a returning player's startup color choice
  }
#endif

  pause(30);
}


#define TWID TABLE_W
#define RMAR WIDTH/2+TWID/2
#define LMAR WIDTH/2-TWID/2
#ifndef LOBBY_MARK_X
#define LOBBY_MARK_X LMAR-2
#endif

static uint8_t lobbyTableIndex;

/// @brief Redraws the lobby cursor: deselects the current row, advances by dy, selects the new row.
static void redrawLobbyCursor(int8_t dy) {
  Table* t;
  uint8_t row;
  char nameBuf[22];
  char playersBuf[7];

  // Visually unselect old table — copy fields locally first to defend
  // against memory corruption between calls (cmoc/CoCo bug in this path).
  t = &clientState.tables.table[lobbyTableIndex];
  strcpy(nameBuf, t->name);
  strcpy(playersBuf, t->players);
  row = 9 + lobbyTableIndex * 2;
  drawBlank(LOBBY_MARK_X, row);
  LOBBY_UNSEL_TEXT(LMAR, row, nameBuf);
  LOBBY_UNSEL_TEXT(RMAR-5, row, playersBuf);

  // Move to new index
  lobbyTableIndex = (dy + lobbyTableIndex + clientState.tables.count) % clientState.tables.count;

  // Visually select new table — same defensive copy
  t = &clientState.tables.table[lobbyTableIndex];
  strcpy(nameBuf, t->name);
  strcpy(playersBuf, t->players);
  row = 9 + lobbyTableIndex * 2;
  drawIcon(LOBBY_MARK_X, row, ICON_MARK);
  LOBBY_SEL_TEXT(LMAR, row, nameBuf);
  LOBBY_SEL_TEXT(RMAR-5, row, playersBuf);
}

/// @brief Shows a screen to select a table to join
void showTableSelectionScreen() {
  static uint8_t shownChip, altChip, redrawScreen;
  static char* localQuery;
  static Table* table;
  state.inGame=lobbyTableIndex=altChip=0;
  
  resetScreenWithBorder();

  // An empty query means a table needs to be selected
  while (strlen(query)==0) {
    // Show names of local player(s)
  
    if (prefs.localPlayerCount==1) {
      strcpy(tempBuffer,"HELLO "); 
      strcat(tempBuffer, prefs.localPlayer[0].name);
      centerTextAlt(18, tempBuffer);
#ifndef SINGLE_LOCAL_PLAYER
#ifdef NARROW_SCREEN
      centerTextAlt(20, "p: ADD LOCAL PLAYERS");
#else
      centerTextAlt(20, "PRESS p TO ADD LOCAL PLAYERS");
#endif
#endif
      
      #ifdef COLOR_TOGGLE
      if (prefs.color)
        drawLine(12,21,1); // P
      #endif

    } else {
      centerTextAlt(18,"local players");
      strcpy(tempBuffer,"");
      for(i=0;i<prefs.localPlayerCount;i++) {
        strcat(tempBuffer, prefs.localPlayer[i].name);
        if (i<prefs.localPlayerCount-1) {
          strcat(tempBuffer, ", ");
        }
      }
      centerText(20, tempBuffer);
    }

    if (clientState.tables.count>0) {
      for(i=0;i<clientState.tables.count;++i) {
        drawSpace(LMAR,9+i*2,TWID);
      }
    }
    waitvsync();
    centerText(12, TABLE_REFRESH_TEXT);
    drawLogo(WIDTH/2-5,0);
    
    centerText(4, "choose a game to join");
    drawText(LMAR,7, "game");
    drawText(RMAR-7,7, "players");
    drawLine(LMAR,8,TWID);
    
    //waitvsync();

    clientState.tables.count = 0;
    apiCall("tables");

    if (clientState.tables.count>0) {
      drawSpace(LMAR,12, TWID);
      for(i=0;i<clientState.tables.count;++i) {
        table = &clientState.tables.table[i];
        j=9+i*2;
        k=RMAR-strlen(table->players);

        LOBBY_UNSEL_TEXT(k, j, table->players);
        LOBBY_UNSEL_TEXT(LMAR,j, table->name);
        
#ifndef NARROW_SCREEN
        // (24 columns: no room beside a long name, and the count says it)
        if (table->players[0]>'0') {
          drawIcon(k-2, j, ICON_PLAYER);
        }
#endif
      }
    } else {
      centerText(12, "no servers are available");
    }

    centerStatusText(LOBBY_STATUS_TEXT);
    
    #ifdef COLOR_TOGGLE
    if (prefs.color) {
      drawLine(6,HEIGHT,1); // R
      drawLine(15,HEIGHT,1); // H
      drawLine(21,HEIGHT,1); // P
      drawLine(30,HEIGHT,1); // Q
    }
    #endif
    
    shownChip=!clientState.tables.count;

    clearCommonInput();
    while (!input.trigger || !clientState.tables.count) {

      if (clientState.tables.count) {
        drawIcon(LOBBY_MARK_X,9+lobbyTableIndex*2, altChip<50 ? ICON_MARK : ICON_MARK_ALT);
      }

      waitvsync();
      altChip=(altChip+1) % 60;
      readCommonInput();

      if (input.key == 'h' || input.key == 'H') {
        saveScreen();
        showHelpScreen();
        if (!restoreScreen()) {
          resetScreenWithBorder();
          break;
        }
      } else if (input.key == 'r' || input.key =='R') {
        drawBlank(LOBBY_MARK_X,9+lobbyTableIndex*2);
        break;
#ifdef COLOR_TOGGLE
      } else if (input.key == 'c' || input.key =='C') {
        prefs.color = cycleNextColor();
        savePrefs();
        break;
#endif
      } else if (input.key == 's' || input.key =='S') {
        prefs.disableSound = !prefs.disableSound;
        soundCursor();
        savePrefs();
#ifndef SINGLE_LOCAL_PLAYER
      } else if (input.key == 'p' || input.key =='P') {
        showPlayerGroupScreen();
        resetScreenWithBorder();
        break;
#endif
      } else if (input.key == 'q' || input.key =='Q') {
        quit();
      } /*else if (input.key != 0) {
        itoa(input.key, tempBuffer, 10);
        drawStatusText(tempBuffer);
      }*/

      if (!shownChip || (clientState.tables.count>0 && input.dirY)) {
        redrawLobbyCursor(input.dirY);
        soundCursor();
        housekeeping();
        shownChip=1;
      }
    }

    if (input.trigger) {
      soundScore();

      // Clear screen and write server name
      resetScreenWithBorder();
      centerText(15, clientState.tables.table[lobbyTableIndex].name);

      strcpy(query, "?table=");
      strcat(query, clientState.tables.table[lobbyTableIndex].table);
      strcpy(tempBuffer, serverEndpoint);
      strcat(tempBuffer, query);

      //  Update server app key in case of reboot 
      write_appkey(AK_LOBBY_CREATOR_ID,  AK_LOBBY_APP_ID, AK_LOBBY_KEY_SERVER, strlen(tempBuffer), tempBuffer);

    }
  }
  
  
  centerText(17, "connecting to server");
  progressAnim(19);
  
  // Reset the game state
  clearRenderState();
  state.waitingOnEndGameContinue = false;
  
  // The query will have the table already, e.g. "?table=1234"

  // Build the queries for each local player
  for(i=0;i<prefs.localPlayerCount;i++) {
    localQuery = state.localPlayer[i].query;
    // Append the table
    strcpy(localQuery, query);

    // When there is more than one local player, send a pov to lock in the visual order
    // so the board view is constant from player to player
    if (prefs.localPlayerCount>1) {
      strcat(localQuery,"&pov=");
      strcat(localQuery,prefs.localPlayer[0].name);
    }

    strcat(localQuery,"&player=");
    strcat(localQuery, prefs.localPlayer[i].name);
  
    // Replace space with + in query
    while (j=*(++localQuery)) {
      if (j==' ')
        *localQuery='+';
    }  
  }
 
  // Join all local players to table
  apiCallForAll("state");
  
  // Reduce wait count for an immediate call
  state.apiCallWait=0;

  state.inGame=true;
}

/// @brief shows in-game menu
void showInGameMenuScreen() {
  static uint8_t y,i,wait;
  
  saveScreen();
  state.inGame =false;
  i=wait=1;
  while (i) {
    
    resetScreenWithBorder();
    
    #ifdef COLOR_CYCLE
    y = HEIGHT/2-5;
    drawBox(INGAME_MENU_X-2,y-2,19,11);
    #elif defined(MENU_Y)
    y = MENU_Y;
    drawBox(INGAME_MENU_X-2,y-2,19,9);
    #else
    y = HEIGHT/2-3;
    drawBox(INGAME_MENU_X-2,y-2,19,9);
    #endif

    drawTextAlt(INGAME_MENU_X,y,    MENU_QUIT_TEXT);
    drawTextAlt(INGAME_MENU_X,y+=2, MENU_HELP_TEXT); 
    #ifdef COLOR_CYCLE
    drawTextAlt(INGAME_MENU_X,y+=2, "  C: color mode");
    #endif
    drawTextAlt(INGAME_MENU_X,y+=2, prefs.disableSound ?  MENU_SOUND_OFF_TEXT : MENU_SOUND_ON_TEXT);
    drawTextAlt(INGAME_MENU_X,y+=2, MENU_ESC_TEXT); 
    
#ifdef NARROW_SCREEN
    centerTextAlt(y+6, "CURRENTLY AT");
    CENTER_SERVER_TEXT(y+7, clientState.game.serverName);
#else
    strcpy(tempBuffer,  "CURRENTLY AT ");
    strcat(tempBuffer, clientState.game.serverName);

    CENTER_SERVER_TEXT(y+6, tempBuffer);
#endif
    clearCommonInput();
    i=1;
    while (i==1) {

      // Wait a short while before Escape can close this window
      // to avoid double tap closing
      if (wait<40) {
        wait++;
      }
      waitvsync();
      readCommonInput();
      switch (input.key) {
        case 's':
        case 'S':
          prefs.disableSound = !prefs.disableSound;
          drawTextAlt(INGAME_MENU_X,y-2, prefs.disableSound ?  MENU_SOUND_OFF_TEXT : MENU_SOUND_ON_TEXT);
          soundScore();
          savePrefs();
          break;
        #ifdef COLOR_CYCLE
        case 'c':
        case 'C':
            prefs.color = cycleNextColor();
            state.drawBoard = true;
            savePrefs();
            i=2;
            break;
        #endif
        case 'h':
        case 'H':
          showHelpScreen();
        case KEY_ESCAPE:
        case KEY_ESCAPE_ALT:
          if (wait>39)
            i=0;
          break;
        case 'q':
        case 'Q':
          resetScreenWithBorder();
          centerText(10, "please wait");

          //  Clear server app key in case of reboot 
          write_appkey(AK_LOBBY_CREATOR_ID,  AK_LOBBY_APP_ID, AK_LOBBY_KEY_SERVER,0, "");
          
          // Inform server player is leaving
          apiCallForAll("leave");
          
          progressAnim(12);
          // Clear query so a new table will be selected
          strcpy(query,"");
          showTableSelectionScreen();

          return;
      }
    }
  }

  // Show game screen again before returning
  
  clearCommonInput();
  
  state.inGame =true;
  if ((!state.drawBoard && !restoreScreen()) || state.drawBoard) {
    clearRenderState();
    processStateChange();
  }
}


