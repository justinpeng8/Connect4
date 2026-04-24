#include <stdio.h>
#include "game.h"

/* test_game.c - local 2 player driver for testing game logic
 * no sockets involved with this file.
 * purely to compile and run game in one terminal to test
 * game logic like game_drop, win detection and draw detection all work correctly */
int main(void)
{
    GameState gs; /* game state: board + who's turn it is */
    game_init(&gs); /* zero out board and set player 1 to go first */

    int col; /* column entered by current player (0-indexed) */
    MoveResult result; /* what happened after the move */

    printf("Connect 4 - Local Test\n");
    printf("Players: X = Player 1, O = Player 2\n");
    game_print(&gs); /* show empty board before any moves */

    while(1) /* keep loooping until win, draw or EOF */
    {
		/* prompt current player to enter column choice */
        printf("Player %d (%c), enter column (0-6): ",
			gs.current_player + 1, /* display as 1 or 2 not 0 or 1 */
			game_token(gs.current_player)); /* show their token symbol */

        if (scanf("%d", &col) != 1) break; /*Read column. If scanf fails exit cleanly */

        result = game_drop(&gs, col); /* attempt move */
        game_print(&gs); /* always redraw move after attempt */

		/* handling invalid moves. Doesn't advance turn, ask player again */
        if (result == MOVE_INVALID_COL || result == MOVE_FULL_COL)
        {
            printf("Invalid move, try again\n");
            continue; /* return to top of while loop */
        }

		/* handing win: current player is not advanced by game_drop
		 * so gs.current_player still refers to winner */
        if (result == MOVE_WIN)
        {
            printf("Player %d (%c) wins!\n", gs.current_player + 1, game_token(gs.current_player));
            break; /* exit game loop */
        }

		/* handle draw: board is full, no winner */
        if (result == MOVE_DRAW)
        {
            printf("It's a draw!\n");
            break; /* exit game loop */
        }

		/* MOVE_OK: game continues. game_drop already advanced current player
		 * so next iteration of the loop will prompt the other player */
    }
    return 0;
}