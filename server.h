#include "game_logic/game.h"

#define PORT 32239

#define MSG_NAME 0
#define MSG_START 1
#define MSG_YOUR_TURN 2
#define MSG_WAIT 3
#define MSG_MOVE 4
#define MSG_ERROR 5
#define MSG_WIN 6
#define MSG_LOSE 7
#define MSG_DRAW 8
#define MSG_REJECT 9
#define MSG_INVALID 10
#define MSG_WAITING 11

typedef struct {
    int type; // use macros defined above, tells what kind of message
    int player;  // which player message is too or from
    char data[64];  // data for name or column choice
    GameState state;    // state of the game used for printing board for client
} message;
