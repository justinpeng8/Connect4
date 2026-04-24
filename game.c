#include <stdio.h>
#include <string.h>
#include "game.h"
/* ----------------- */
/* Internal Helpers */
/* ---------------- */

/* called after a piece is placed at (row, col)
 * Checks adjacent cells in 4 directions from that cell to see if
 * there are 4 in a row of the same token. Return 1 if yes, 0 if no
 *
 * Only checking from last placed piece
 * everything else on board validated from previous turns. */
static int check_win(const GameState *gs, int row, int col)
{
    char token = gs->board[row][col];
    int r, c, count;

	/* Each entry is a {row_delta, col_delta} pair defining a direction
	 * {0, 1}: horizontal
	 * {1, 0}: vertical
	 * {1, 1}: diagonal top-left to bottom-right
	 * {1, -1}: diagonal top-right to bottom-left */
    int dirs[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};

    for (int d = 0; d < 4; d++)
    {
        int dr = dirs[d][0]; /* row step for this direction */
        int dc = dirs[d][1]; /* col step for this direction */
        count = 1;

		/* traverse in positive direction */
        r = row + dr;
        c = col + dc;
        while (r >= 0 && r < ROWS && c >= 0 && c < COLS && gs->board[r][c] == token)
        {
            count++; /* found another matching token, extend run */
            r += dr;
            c += dc;
        }

		/* traverse in negative direction */
        r = row - dr;
        c = col - dc;
        while (r >= 0 && r < ROWS && c >= 0 && c < COLS && gs->board[r][c] == token)
        {
            count++; /* similar to positive direction, found matching token */
            r -= dr;
            c -= dc;
        }

        if (count >= 4) return 1; /* check win condition (if player has 4 in a row this player wins */
    }
    return 0; /* no winning line found in any direction */
}

/* check if top row is full (if top row full entire board full), meaning game ends in a draw */
static int check_draw(const GameState *gs)
{
    for (int c = 0; c < COLS; c++)
    {
        if (gs->board[0][c] == EMPTY) return 0; /* found empty cell meaning game isn't a draw */
    }
    return 1; /* every top cell is occupied - board is full */
}
/* ---------- */
/* Public API */
/* ---------- */

/* set up fresh game
 * memset fills every byte of the board array with the empty character ' '
 * sets current_player to 0 so Player 1 (X) always goes first */
void game_init(GameState *gs)
{
    memset(gs->board, EMPTY, sizeof(gs->board)); /* set entire board to spaces */
    gs->current_player = 0; /* Player 1 goes first */
}

/* main move function. Places piece for current
 * player in given column, then returns what happened */
MoveResult game_drop(GameState *gs, int col)
{
	/* make sure col is valid column index */
    if (col < 0 || col >= COLS) return MOVE_INVALID_COL;
	/* make sure top cell of col is empty */
    if (gs->board[0][col] != EMPTY) return MOVE_FULL_COL;

	/* find lowest empty role in column.
	 * start from bottom row and move up until empty cell found */
    int row = ROWS - 1; /* start at bottom of col */
    while (gs->board[row][col] != EMPTY) row--; /* move up until empty */

    gs->board[row][col] = game_token(gs->current_player); /* place current_player token in cell */

	/* check if move created winning line.
 	 * Does not advance current player, caller needs to know who won which is current player */
    if (check_win(gs, row, col)) return MOVE_WIN;

	/* check if board is completely full */
	if (check_draw(gs)) return MOVE_DRAW;

	/* game continues - switch to other player
	 * 1 - 0 = 1 and 1 - 1 = 0 so this toggles between 0 and 1 */
    gs->current_player = 1 - gs->current_player;
    return MOVE_OK;
}

/* render game board to stdout in readable format
 * Example output for an empty board:
 *
 * |               |
 * |               |
 * |               |
 * |               |
 * |               |
 * |               |
 * +---------------+
 *   0 1 2 3 4 5 6
 */
void game_print(const GameState *gs)
{
    printf("\n");
    for (int r = 0; r < ROWS; r++)
    {
        printf("| "); /* left border */
        for (int c = 0; c < COLS; c++)
        {
            printf("%c ", gs->board[r][c]); /* cell contents + space */
        }
        printf("|\n"); /* right border + newline */
    }
	/* print bottom border */
    printf("+-");
    for (int c = 0; c < COLS; c++)
    {
        printf("--"); /* two dashes per column */
    }
	printf("+\n");

	/* Print column numbers for players reference */
	printf("  ");
	for (int c = 0 ; c < COLS; c++)
	{
    	printf("%d ", c);
	}
    printf("\n\n");
}

/* convert a player index to their display character
 * player 0 -> 'X' (PLAYER1)
 * player 1 - > 'O' (PLAYER2) */
char game_token(int player)
{
    return player == 0 ? PLAYER1 : PLAYER2;
}