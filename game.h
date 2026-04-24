#ifndef GAME_H
#define GAME_H

#define ROWS 6
#define COLS 7
#define EMPTY ' ' /* empty cell represented by space character */
#define PLAYER1 'X' /* player 1 token character */
#define PLAYER2 'O' /* player 2 token character */

typedef struct
{
    char board[ROWS][COLS]; /* array representing board */
    int current_player; /* 0 = Player1 (X), 1 = Player2 (O) */
} GameState;

typedef enum
{
    MOVE_OK, /* valid move, game continues */
    MOVE_WIN, /* valid move, this player wins */
    MOVE_DRAW, /* move was valid, board is now full with no winner */
    MOVE_INVALID_COL, /* Column is out of range */
    MOVE_FULL_COL, /* Column is full */
} MoveResult;

/* Initialize (or reset) the game state */
void game_init(GameState *gs);

/* Drop a piece for the current player into col (0-indexed).
 * Returns MOVE_OK, MOVE_WIN, MOVE_DRAW, or an error code
 * On success, advances current player. */
MoveResult game_drop(GameState *gs, int col);

/* Print the board to stdout (local testing) */
void game_print(const GameState *gs);

/* Return the char token for a player index (0 or 1) */
char game_token(int player);

#endif