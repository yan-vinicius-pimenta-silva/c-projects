#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

static void reset_board(char board[3][3])
{
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            board[i][j] = ' ';
        }
    }
}

static void print_board(const char board[3][3])
{
    printf("\n %c | %c | %c \n", board[0][0], board[0][1], board[0][2]);
    printf("---|---|---\n");
    printf(" %c | %c | %c \n", board[1][0], board[1][1], board[1][2]);
    printf("---|---|---\n");
    printf(" %c | %c | %c \n\n", board[2][0], board[2][1], board[2][2]);
}

static char check_winner(const char board[3][3])
{
    for (int i = 0; i < 3; ++i) {
        if (board[i][0] != ' ' && board[i][0] == board[i][1] && board[i][1] == board[i][2]) {
            return board[i][0];
        }
        if (board[0][i] != ' ' && board[0][i] == board[1][i] && board[1][i] == board[2][i]) {
            return board[0][i];
        }
    }
    if (board[0][0] != ' ' && board[0][0] == board[1][1] && board[1][1] == board[2][2]) {
        return board[0][0];
    }
    if (board[0][2] != ' ' && board[0][2] == board[1][1] && board[1][1] == board[2][0]) {
        return board[0][2];
    }
    return ' ';
}

int main(void)
{
    char board[3][3];
    reset_board(board);

    char player = 'X';
    int moves = 0;

    while (moves < 9) {
        print_board(board);
        int row = 0;
        int col = 0;
        printf("Player %c - enter row (1-3) and column (1-3): ", player);
        if (scanf("%d %d", &row, &col) != 2) {
            puts("Invalid input.");
            return 1;
        }
        --row;
        --col;
        if (row < 0 || row > 2 || col < 0 || col > 2 || board[row][col] != ' ') {
            puts("Invalid move, try again.");
            continue;
        }
        board[row][col] = player;
        ++moves;

        char winner = check_winner(board);
        if (winner != ' ') {
            print_board(board);
            printf("Player %c wins!\n", winner);
            return 0;
        }
        player = (player == 'X') ? 'O' : 'X';
    }

    print_board(board);
    puts("Draw!");
    return 0;
}
