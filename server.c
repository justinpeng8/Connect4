#include <stdio.h>
#include <stdlib.h>
#include <string.h>    // for memset, strncpy
#include <unistd.h>    // for read, write, close
#include <sys/socket.h>
#include <netinet/in.h>
#include "server.h"

// globals
int client_fds[2];    // fd for clients
char name1[20];    //player1 name
char name2[20];    //player2 name
GameState gs;
int current_turn = 0;    // which players turn, 0 for p1, 1 for p2

// function declarations
void handle_new_connection(int listen);
void handle_message(int client);
void start_game(void);
void handle_move(message new_message);
void reset_game(void);
void disconnect_client(int fd_index);

// sends a message to a client fd, closes and cleans up the client on failure
// fd_index is 0 or 1 (index into client_fds[])
// buf and len are passed directly to write()
// returns 0 on success, -1 if the write failed and client was disconnected
int send_message(int fd_index, const void *buf, size_t len) {
    if (write(client_fds[fd_index], buf, len) != (ssize_t)len) {
        perror("write");
        disconnect_client(fd_index);
        return -1;
    }
    return 0;
}

int main(void) {
    int listen_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_socket == -1) {
        perror("listen socket");
        exit(1);
    }

    int opt = 1;
    if (setsockopt(listen_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt");
	close(listen_socket);
        exit(1);
    }

    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = INADDR_ANY;
    memset(&(addr.sin_zero), 0, 8);

    if (bind(listen_socket, (struct sockaddr *) &addr, sizeof(struct sockaddr_in)) == -1) {
        perror("bind");
        close(listen_socket);
        exit(1);
    }

    if (listen(listen_socket, 5) < 0) {
        perror("listen");
        close(listen_socket);
        exit(1);
    }

    fd_set fds;
    client_fds[0] = -1;    // fd for player 1
    client_fds[1] = -1;    // fd for player 2
    name1[0] = '\0';
    name2[0] = '\0';

    while (1) {
        FD_ZERO(&fds);
        FD_SET(listen_socket, &fds);
        int largest_fd = listen_socket;

        // add player 1 to fd set if connected
        if (client_fds[0] != -1) {
            FD_SET(client_fds[0], &fds);
            if (largest_fd < client_fds[0]) {
                largest_fd = client_fds[0];
            }
        }
        // add player 2 to fd set if connected
        if (client_fds[1] != -1) {
            FD_SET(client_fds[1], &fds);
            if (largest_fd < client_fds[1]) {
                largest_fd = client_fds[1];
            }
        }
        // block until a fd is ready
        if (select(largest_fd + 1, &fds, NULL, NULL, NULL) < 0) {
            perror("select");
	    disconnect_client(0);
    	    disconnect_client(1);
    	    close(listen_socket);
            exit(1);
        }
        // check if there is a new connection
        if (FD_ISSET(listen_socket, &fds)) {
            handle_new_connection(listen_socket);
        }
        // check if the clients have written anything
        if (client_fds[0] != -1 && FD_ISSET(client_fds[0], &fds)) {
            handle_message(client_fds[0]);
        }
        if (client_fds[1] != -1 && FD_ISSET(client_fds[1], &fds)) {
            handle_message(client_fds[1]);
        }

    }

}

void handle_new_connection(int listen) {
    struct sockaddr_in player_addr;
    player_addr.sin_family = AF_INET;
    unsigned int player_len = sizeof(struct sockaddr_in);
    int new_client = accept(listen, (struct sockaddr *) &player_addr, &player_len);

        if (new_client == -1) {
        perror("accept");
        return;
    }
    int player_num;
    if (client_fds[0] == -1) {
        client_fds[0] = new_client;
	player_num = 1;
    }
    else if (client_fds[1] == -1) {
        client_fds[1] = new_client;
        player_num = 2;
    }
    else {
        // Maybe write game is full?
        if (write(new_client, "Game is full\r\n", 14) < 0) {
            perror("write");
        }
        close(new_client);
        return;
    }

    message msg;
    memset(&msg, 0, sizeof(message));
    msg.type = MSG_NAME;
    msg.player = player_num;
    if (write(new_client, &msg, sizeof(message)) != sizeof(message)) {
        perror("write");
        close(new_client);
        // clear the slot we just assigned
        if (player_num == 1) client_fds[0] = -1;
        else client_fds[1] = -1;
    }
    return;
}

void handle_message(int client) {
    message new_message;
    int r = read(client, &new_message, sizeof(message));
    if (r <= 0) {
        // find which slot this client is in and clean it up
        int disconnected = -1;
        for (int i = 0; i < 2; i++) {
            if (client_fds[i] == client) {
                disconnected = i;
                break;
            }
        }
        if (disconnected != -1) {
            disconnect_client(disconnected);
            // notify the other player if still connected
            int other = 1 - disconnected;
            if (client_fds[other] != -1) {
                message msg;
                memset(&msg, 0, sizeof(message));
                msg.type = MSG_ERROR;
                snprintf(msg.data, sizeof(msg.data), "Other player disconnected.");
                send_message(other, &msg, sizeof(message));
            }
            reset_game();
        }
        return;
    }
    // client sending name
    if (new_message.type == MSG_NAME) {
        if (new_message.player == 1) {
            strncpy(name1, new_message.data, 20);
            message waiting;
	    memset(&waiting, 0, sizeof(message));
	    waiting.type = MSG_WAITING;
	    send_message(0, &waiting, sizeof(message));
        }
        else if (new_message.player == 2) {
            strncpy(name2, new_message.data, 20);
            message waiting;
            memset(&waiting, 0, sizeof(message));
            waiting.type = MSG_WAITING;
            send_message(1, &waiting, sizeof(message));
        }

        if (name1[0] != '\0' && name2[0] != '\0') {
            start_game();
    }
    return;
    }

    else if (new_message.type == MSG_MOVE) {
        handle_move(new_message);
        return;
    }
}

void start_game() {
    game_init(&gs); 
    current_turn = 0;

    // tell both players the game is starting
    message msg;
    memset(&msg, 0, sizeof(message));
    msg.type = MSG_START;
    snprintf(msg.data, sizeof(msg.data), "%s vs %s", name1, name2);
    send_message(0, &msg, sizeof(message));
    send_message(1, &msg, sizeof(message));

    // tell player 1 to go
    memset(&msg, 0, sizeof(message));
    msg.type = MSG_YOUR_TURN;
    msg.player = 1;
    msg.state = gs;
    send_message(0, &msg, sizeof(message));

    // tell player 2 to wait
    memset(&msg, 0, sizeof(message));
    msg.type = MSG_WAIT;
    msg.player = 2;
    msg.state = gs;
    send_message(1, &msg, sizeof(message));
}

void handle_move(message new_message) {

    // wrong player sends message
    if (new_message.player != current_turn + 1) {
        message reject_turn;
        memset(&reject_turn, 0, sizeof(message));
        reject_turn.type = MSG_REJECT;
        send_message(new_message.player - 1, &reject_turn, sizeof(message));
        return;
    }

    int col = new_message.data[0];  
    MoveResult result = game_drop(&gs, col); /* attempt move */
    if (result == MOVE_INVALID_COL || result == MOVE_FULL_COL) {
        message invalid_move;
        memset(&invalid_move, 0, sizeof(message));
        invalid_move.type = MSG_INVALID;
        invalid_move.state = gs;
        send_message(new_message.player - 1, &invalid_move, sizeof(message));
        return;
    }
    if (result == MOVE_WIN) {
        message win_message;
        memset(&win_message, 0, sizeof(message));
        win_message.type = MSG_WIN;
        win_message.state = gs;

        message lose_message;
        memset(&lose_message, 0, sizeof(message));
        lose_message.type = MSG_LOSE;
        lose_message.state = gs;

        if (current_turn == 0) {
            send_message(0, &win_message, sizeof(message));
            send_message(1, &lose_message, sizeof(message));
	    reset_game();
            return;
        }
        else {
            send_message(1, &win_message, sizeof(message));
            send_message(0, &lose_message, sizeof(message));
	    reset_game();
            return;
        }
    }

		/* handle draw: board is full, no winner */
    if (result == MOVE_DRAW) {
        message draw_message;
        memset(&draw_message, 0, sizeof(message));
        draw_message.type = MSG_DRAW;
        draw_message.state = gs;
        send_message(0, &draw_message, sizeof(message));
        send_message(1, &draw_message, sizeof(message));
	reset_game();
        return;
    }

    // print board for both players, tell one to wait, other to play
    message next_message1;
    memset(&next_message1, 0, sizeof(message));
    next_message1.player = 1;
    message next_message2;
    memset(&next_message2, 0, sizeof(message));
    next_message2.player = 2;

    // player 1 sent their move
    if (new_message.player == 1) {
        next_message1.type = MSG_WAIT;
        next_message1.state = gs;
        if (send_message(0, &next_message1, sizeof(message)) < 0) return;

        next_message2.type = MSG_YOUR_TURN;
        next_message2.state = gs;
        if (send_message(1, &next_message2, sizeof(message)) < 0) return;

        current_turn = 1 - current_turn;
        return;
    }

    // player 2 sent their move
    else if (new_message.player == 2) {
        next_message2.type = MSG_WAIT;
        next_message2.state = gs;
        if (send_message(1, &next_message2, sizeof(message)) < 0) return;

        next_message1.type = MSG_YOUR_TURN;
        next_message1.state = gs;
        if (send_message(0, &next_message1, sizeof(message)) < 0) return;

        current_turn = 1 - current_turn;
        return;
    }
}

void disconnect_client(int fd_index) {
    if (client_fds[fd_index] != -1) {
        close(client_fds[fd_index]);
        client_fds[fd_index] = -1;
    }
}

void reset_game(void) {
    for (int i = 0; i < 2; i++) {
        disconnect_client(i);
    }
    name1[0] = '\0';
    name2[0] = '\0';
    current_turn = 0;
    game_init(&gs);  // clears board and resets current_player
}
