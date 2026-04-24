#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "server.h"

#define SERVER_IP "127.0.0.1"

static void print_board(const GameState *gs) {
    printf("\n");
    for (int r = 0; r < ROWS; r++) {
        printf("| ");
        for (int c = 0; c < COLS; c++) {
            printf("%c ", gs->board[r][c]);
        }
        printf("|\n");
    }

    printf("+-");
    for (int c = 0; c < COLS; c++) {
        printf("--");
    }
    printf("+\n");

    printf("  ");
    for (int c = 0; c < COLS; c++) {
        printf("%d ", c);
    }
    printf("\n\n");
}

int main(void) {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("socket");
        exit(1);
    }

    struct sockaddr_in server;
    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);

    if (inet_pton(AF_INET, SERVER_IP, &server.sin_addr) != 1) {
        perror("inet_pton");
        close(sock);
        exit(1);
    }

    if (connect(sock, (struct sockaddr *)&server, sizeof(server)) < 0) {
        perror("connect");
        close(sock);
        exit(1);
    }

    printf("Connected to server\n");

    message assignment;
    int r = read(sock, &assignment, sizeof(message));
    if (r <= 0) {
        printf("Failed to receive player assignment\n");
        close(sock);
        exit(1);
    }
    int player = assignment.player;
    printf("You are player %d\n", player);

    char name[20];
    printf("Enter your name: ");
    if (scanf("%19s", name) != 1) {
        printf("Invalid name input\n");
        close(sock);
        exit(1);
    }

    message msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = MSG_NAME;
    msg.player = player;
    strncpy(msg.data, name, sizeof(msg.data) - 1);

    if (write(sock, &msg, sizeof(msg)) < 0) {
        perror("write");
        close(sock);
        exit(1);
    }

    while (1) {
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(sock, &fds);
        FD_SET(STDIN_FILENO, &fds);
        int maxfd = sock > STDIN_FILENO ? sock : STDIN_FILENO;

        if (select(maxfd + 1, &fds, NULL, NULL, NULL) < 0) {
            perror("select");
            close(sock);
            exit(1);
        }

        // user typed something
        if (FD_ISSET(STDIN_FILENO, &fds)) {
            int col;
            if (scanf("%d", &col) != 1) {
                printf("Invalid input\n");
                // flush stdin to avoid infinite loop on bad input
                int c;
                while ((c = getchar()) != '\n' && c != EOF);
                continue;
            }
            message move;
            memset(&move, 0, sizeof(move));
            move.type = MSG_MOVE;
            move.player = player;
            move.data[0] = (char)col;
            if (write(sock, &move, sizeof(move)) < 0) {
                perror("write");
                close(sock);
                exit(1);
            }
        }

        // server sent something
        if (FD_ISSET(sock, &fds)) {
            message incoming;
            int r = read(sock, &incoming, sizeof(incoming));
            if (r <= 0) {
                printf("Disconnected from server\n");
                break;
            }

            switch (incoming.type) {
                case MSG_WAITING:
                    printf("\nWaiting for other player\n");
                    break;

                case MSG_START:
                    printf("\nGame started: %s\n", incoming.data);
                    break;

                case MSG_YOUR_TURN:
                    printf("\nYour turn!\n");
                    print_board(&incoming.state);
                    printf("Enter column (0-6): ");
                    fflush(stdout);
                    break;

                case MSG_WAIT:
                    printf("\nWaiting for other player...\n");
                    print_board(&incoming.state);
                    break;

                case MSG_INVALID:
                    printf("\nInvalid move. Try again.\n");
                    print_board(&incoming.state);
                    printf("Enter column (0-6): ");
                    fflush(stdout);
                    break;

                case MSG_REJECT:
                    printf("\nNot your turn.\n");
                    break;

                case MSG_ERROR:
                    printf("\nServer error: %s\n", incoming.data);
                    if (strncmp(incoming.data, "Other player disconnected.", sizeof(incoming.data)) == 0) {
                        close(sock);
                        return 0;
                    }
                    break;

                case MSG_WIN:
                    printf("\nYou win!\n");
                    print_board(&incoming.state);
                    close(sock);
                    return 0;

                case MSG_LOSE:
                    printf("\nYou lose.\n");
                    print_board(&incoming.state);
                    close(sock);
                    return 0;

                case MSG_DRAW:
                    printf("\nDraw.\n");
                    print_board(&incoming.state);
                    close(sock);
                    return 0;

                default:
                    printf("\nUnknown message type: %d\n", incoming.type);
                    break;
            }
        }
    }

    close(sock);
    return 0;
}
