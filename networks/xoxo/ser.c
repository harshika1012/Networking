#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <ctype.h>

#define PORT 8080
#define MAXLINE 1024

// Function to compare two sockaddr_in structs
int compare_sockaddr(struct sockaddr_in *addr1, struct sockaddr_in *addr2) {
    return addr1->sin_addr.s_addr == addr2->sin_addr.s_addr &&
           addr1->sin_port == addr2->sin_port;
}

// Function to validate the input format
int valid(char* input) {
    if (isdigit(input[0]) && input[1] == ' ' && isdigit(input[2])) {
        char a = input[0];
        char b = input[2];
        if ((a == '1' || a == '2' || a == '3') && (b == '1' || b == '2' || b == '3')) {
            return 1;
        }
        return 0;
    }
    return 0;
}

int isPositionTaken(char board[3][3], int row, int col) {
    return board[row-1][col-1] != 'a';
}

void print_arr(char arr[][3]) {
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            printf("%c ", arr[i][j]);
        }
        printf("\n");
    }
}

void clean_the_data(char arr[][3]) {
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            arr[i][j] = 'a';
        }
    }
}

int count_possible_places(char arr[][3]) {
    int count = 0;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (arr[i][j] == 'a') {
                count++;
            }
        }
    }
    return count; // Return 1 if no places are left -> Draw
}

int game_completion(char arr[][3]) {
    // Player 1 win conditions
    if ((arr[0][0] == 'X' && arr[0][1] == 'X' && arr[0][2] == 'X') ||
        (arr[1][0] == 'X' && arr[1][1] == 'X' && arr[1][2] == 'X') ||
        (arr[2][0] == 'X' && arr[2][1] == 'X' && arr[2][2] == 'X') ||
        (arr[0][0] == 'X' && arr[1][0] == 'X' && arr[2][0] == 'X') ||
        (arr[0][1] == 'X' && arr[1][1] == 'X' && arr[2][1] == 'X') ||
        (arr[0][2] == 'X' && arr[1][2] == 'X' && arr[2][2] == 'X') ||
        (arr[0][0] == 'X' && arr[1][1] == 'X' && arr[2][2] == 'X') ||
        (arr[0][2] == 'X' && arr[1][1] == 'X' && arr[2][0] == 'X')) {
        return 1;  // Player 1 wins
    }
    // Player 2 win conditions
    if ((arr[0][0] == 'O' && arr[0][1] == 'O' && arr[0][2] == 'O') ||
        (arr[1][0] == 'O' && arr[1][1] == 'O' && arr[1][2] == 'O') ||
        (arr[2][0] == 'O' && arr[2][1] == 'O' && arr[2][2] == 'O') ||
        (arr[0][0] == 'O' && arr[1][0] == 'O' && arr[2][0] == 'O') ||
        (arr[0][1] == 'O' && arr[1][1] == 'O' && arr[2][1] == 'O') ||
        (arr[0][2] == 'O' && arr[1][2] == 'O' && arr[2][2] == 'O') ||
        (arr[0][0] == 'O' && arr[1][1] == 'O' && arr[2][2] == 'O') ||
        (arr[0][2] == 'O' && arr[1][1] == 'O' && arr[2][0] == 'O')) {
        return 2;  // Player 2 wins
    }
    return 0;
}

char* copy_to_str(char arr[][3], char* str) {
    int k = 0;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            str[k++] = arr[i][j];
        }
    }
    return str;
}

int main() {
    int sockfd;
    char buffer[MAXLINE];
    struct sockaddr_in servaddr, cliaddr1, cliaddr2, cliaddr;
    int client_count = 0;
    socklen_t len;  
    int n;
    int current_turn = 1; // 1 for client 1, 2 for client 2
    char replay_buffer1[MAXLINE], replay_buffer2[MAXLINE];

    char board[3][3];
    clean_the_data(board);

    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("socket creation failed");
        exit(EXIT_FAILURE);
    }

    memset(&servaddr, 0, sizeof(servaddr));
    memset(&cliaddr1, 0, sizeof(cliaddr1));
    memset(&cliaddr2, 0, sizeof(cliaddr2));

    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = INADDR_ANY;
    servaddr.sin_port = htons(PORT);

    if (bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr)) < 0) {
        perror("bind failed");
        exit(EXIT_FAILURE);
    }

    len = sizeof(cliaddr);

    // Wait for both clients to connect
    while (client_count < 2) {
        n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL, (struct sockaddr *)&cliaddr, &len);
        buffer[n] = '\0';

        if (client_count == 0) {
            cliaddr1 = cliaddr;
            client_count++;
            printf("Client 1 connected: %s\n", buffer);
        } else if (client_count == 1 && !compare_sockaddr(&cliaddr, &cliaddr1)) {
            cliaddr2 = cliaddr;
            client_count++;
            printf("Client 2 connected: %s\n", buffer);
        }

        sendto(sockfd, "Connected to server", strlen("Connected to server"), MSG_CONFIRM, (struct sockaddr *)&cliaddr, len);
    }

    while (1) {  // Main loop to handle replays
        clean_the_data(board); // Clean the board for a fresh start
        current_turn = 1; // Start with player 1

        // Start the game by sending "Your turn" to Client 1
        sendto(sockfd, "Your turn", strlen("Your turn"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);

        while (1) {  // Inner loop for the actual game logic
            print_arr(board);

            // Check for game completion (win or draw)
            int finish = game_completion(board);
            if (finish == 1) {
                printf("-----Player 1 Won!!-----\n");
                sendto(sockfd, "Player 1 Won!", strlen("Player 1 Won!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
                sendto(sockfd, "Player 1 Won!", strlen("Player 1 Won!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
                break;
            } else if (finish == 2) {
                printf("-----Player 2 Won!!-----\n");
                sendto(sockfd, "Player 2 Won!", strlen("Player 2 Won!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
                sendto(sockfd, "Player 2 Won!", strlen("Player 2 Won!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
                break;
            }

            // Check for draw
            if (count_possible_places(board) == 0) {
                printf("-----Draw!!-----\n");
                sendto(sockfd, "Draw!!", strlen("Draw!!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
                sendto(sockfd, "Draw!!", strlen("Draw!!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
                break;
            }

            // Receive input from the client whose turn it is
            n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL, (struct sockaddr *)&cliaddr, &len);
            buffer[n] = '\0';

            // Check if the input came from the correct client
            if ((current_turn == 1 && compare_sockaddr(&cliaddr, &cliaddr2)) || 
                (current_turn == 2 && compare_sockaddr(&cliaddr, &cliaddr1))) {
                // Wrong client tried to make a move
                sendto(sockfd, "It's not your turn!", strlen("It's not your turn!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr, len);
                continue;  // Wait for the correct player's input
            }

            printf("Client %d sent: %s\n", current_turn, buffer);

            // Validate input
            if (valid(buffer)) {
                int row = buffer[0] - '0';
                int col = buffer[2] - '0';

                // Check if the position is taken
                if (isPositionTaken(board, row, col)) {
                    sendto(sockfd, "Position taken, try again.", strlen("Position taken, try again."), MSG_CONFIRM,
                           (current_turn == 1 ? (struct sockaddr *)&cliaddr1 : (struct sockaddr *)&cliaddr2), len);
                    continue;
                }

                // Update the board
                board[row - 1][col - 1] = (current_turn == 1) ? 'X' : 'O';

                // Send the updated board to both clients
                char board_str[10];
                copy_to_str(board, board_str);
                board_str[9] = '\0';

                sendto(sockfd, board_str, strlen(board_str), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
                sendto(sockfd, board_str, strlen(board_str), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);

                // Alternate turn
                current_turn = (current_turn == 1) ? 2 : 1;

                // Notify the next player that it's their turn
                if (current_turn == 1) {
                    sendto(sockfd, "Your turn", strlen("Your turn"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
                } else {
                    sendto(sockfd, "Your turn", strlen("Your turn"), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
                }
            } else {
                // Invalid input
                sendto(sockfd, "Invalid input. Try again.", strlen("Invalid input. Try again."), MSG_CONFIRM,
                       (current_turn == 1 ? (struct sockaddr *)&cliaddr1 : (struct sockaddr *)&cliaddr2), len);
            }
        }

        // After game completion, ask both clients if they want to play again
        sendto(sockfd, "Do you want to play again? (yes/no)", strlen("Do you want to play again? (yes/no)"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
        sendto(sockfd, "Do you want to play again? (yes/no)", strlen("Do you want to play again? (yes/no)"), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);

        // Receive responses from both clients
        n = recvfrom(sockfd, replay_buffer1, MAXLINE, MSG_WAITALL, (struct sockaddr *)&cliaddr1, &len);
        replay_buffer1[n] = '\0';
        n = recvfrom(sockfd, replay_buffer2, MAXLINE, MSG_WAITALL, (struct sockaddr *)&cliaddr2, &len);
        replay_buffer2[n] = '\0';

        // Check if both players want to play again
        if (strcmp(replay_buffer1, "yes") == 0 && strcmp(replay_buffer2, "yes") == 0) {
            printf("Both players want to play again. Restarting the game...\n");
            continue;  // Restart the game
        } else {
            printf("One or both players do not want to play again. Ending the game...\n");
            sendto(sockfd, "exit", strlen("exit"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
            sendto(sockfd, "exit", strlen("exit"), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
            break;  // Exit the game loop and terminate the server
        }
    }

    close(sockfd);
    return 0;
}





// #include <stdio.h>
// #include <stdlib.h> /// WORKING FOR SINGLE CASE PERFECTLY
// #include <unistd.h>
// #include <string.h>
// #include <sys/types.h>
// #include <sys/socket.h>
// #include <arpa/inet.h>
// #include <netinet/in.h>
// #include <ctype.h>

// #define PORT 8080
// #define MAXLINE 1024

// // Function to compare two sockaddr_in structs
// int compare_sockaddr(struct sockaddr_in *addr1, struct sockaddr_in *addr2) {
//     return addr1->sin_addr.s_addr == addr2->sin_addr.s_addr &&
//            addr1->sin_port == addr2->sin_port;
// }

// // Function to validate the input format
// int valid(char* input) {
//     if (isdigit(input[0]) && input[1] == ' ' && isdigit(input[2])) {
//         char a = input[0];
//         char b = input[2];
//         if ((a == '1' || a == '2' || a == '3') && (b == '1' || b == '2' || b == '3')) {
//             return 1;
//         }
//         return 0;
//     }
//     return 0;
// }

// int isPositionTaken(char board[3][3], int row, int col) {
//     return board[row-1][col-1] != 'a';
// }

// void print_arr(char arr[][3]) {
//     for (int i = 0; i < 3; i++) {
//         for (int j = 0; j < 3; j++) {
//             printf("%c ", arr[i][j]);
//         }
//         printf("\n");
//     }
// }

// void clean_the_data(char arr[][3]) {
//     for (int i = 0; i < 3; i++) {
//         for (int j = 0; j < 3; j++) {
//             arr[i][j] = 'a';
//         }
//     }
// }

// int count_possible_places(char arr[][3]) {
//     int count = 0;
//     for (int i = 0; i < 3; i++) {
//         for (int j = 0; j < 3; j++) {
//             if (arr[i][j] == 'a') {
//                 count++;
//             }
//         }
//     }
//     printf("%d\n",count);
//     return count; // Return 1 if no places are left -> Draw
// }

// int game_completion(char arr[][3]) {
//     // Player 1 win conditions
//     if ((arr[0][0] == 'X' && arr[0][1] == 'X' && arr[0][2] == 'X') ||
//         (arr[1][0] == 'X' && arr[1][1] == 'X' && arr[1][2] == 'X') ||
//         (arr[2][0] == 'X' && arr[2][1] == 'X' && arr[2][2] == 'X') ||
//         (arr[0][0] == 'X' && arr[1][0] == 'X' && arr[2][0] == 'X') ||
//         (arr[0][1] == 'X' && arr[1][1] == 'X' && arr[2][1] == 'X') ||
//         (arr[0][2] == 'X' && arr[1][2] == 'X' && arr[2][2] == 'X') ||
//         (arr[0][0] == 'X' && arr[1][1] == 'X' && arr[2][2] == 'X') ||
//         (arr[0][2] == 'X' && arr[1][1] == 'X' && arr[2][0] == 'X')) {
//         return 1;  // Player 1 wins
//     }
//     // Player 2 win conditions
//     if ((arr[0][0] == 'O' && arr[0][1] == 'O' && arr[0][2] == 'O') ||
//         (arr[1][0] == 'O' && arr[1][1] == 'O' && arr[1][2] == 'O') ||
//         (arr[2][0] == 'O' && arr[2][1] == 'O' && arr[2][2] == 'O') ||
//         (arr[0][0] == 'O' && arr[1][0] == 'O' && arr[2][0] == 'O') ||
//         (arr[0][1] == 'O' && arr[1][1] == 'O' && arr[2][1] == 'O') ||
//         (arr[0][2] == 'O' && arr[1][2] == 'O' && arr[2][2] == 'O') ||
//         (arr[0][0] == 'O' && arr[1][1] == 'O' && arr[2][2] == 'O') ||
//         (arr[0][2] == 'O' && arr[1][1] == 'O' && arr[2][0] == 'O')) {
//         return 2;  // Player 2 wins
//     }
//     return 0;
// }

// char* copy_to_str(char arr[][3], char* str) {
//     int k = 0;
//     for (int i = 0; i < 3; i++) {
//         for (int j = 0; j < 3; j++) {
//             str[k++] = arr[i][j];
//         }
//     }
//     return str;
// }

// int main() {
//     int sockfd;
//     char buffer[MAXLINE];
//     struct sockaddr_in servaddr, cliaddr1, cliaddr2, cliaddr;
//     int client_count = 0;
//     socklen_t len;  
//     int n;
//     int current_turn = 1; // 1 for client 1, 2 for client 2

//     char board[3][3];
//     clean_the_data(board);

//     if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
//         perror("socket creation failed");
//         exit(EXIT_FAILURE);
//     }

//     memset(&servaddr, 0, sizeof(servaddr));
//     memset(&cliaddr1, 0, sizeof(cliaddr1));
//     memset(&cliaddr2, 0, sizeof(cliaddr2));

//     servaddr.sin_family = AF_INET;
//     servaddr.sin_addr.s_addr = INADDR_ANY;
//     servaddr.sin_port = htons(PORT);

//     if (bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr)) < 0) {
//         perror("bind failed");
//         exit(EXIT_FAILURE);
//     }

//     len = sizeof(cliaddr);

//     // Wait for both clients to connect
//     while (client_count < 2) {
//         n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL, (struct sockaddr *)&cliaddr, &len);
//         buffer[n] = '\0';

//         if (client_count == 0) {
//             cliaddr1 = cliaddr;
//             client_count++;
//             printf("Client 1 connected: %s\n", buffer);
//         } else if (client_count == 1 && !compare_sockaddr(&cliaddr, &cliaddr1)) {
//             cliaddr2 = cliaddr;
//             client_count++;
//             printf("Client 2 connected: %s\n", buffer);
//         }

//         sendto(sockfd, "Connected to server", strlen("Connected to server"), MSG_CONFIRM, (struct sockaddr *)&cliaddr, len);
//     }

//     // Start the game by sending "Your turn" to Client 1
//     sendto(sockfd, "Your turn", strlen("Your turn"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
    
//     // Main game loop
//     while (1) {
//         print_arr(board);

//         // Check for game completion (win or draw)
//         int finish = game_completion(board);
//         if (finish == 1) {
//             printf("-----Player 1 Won!!-----\n");
//             sendto(sockfd, "Player 1 Won!", strlen("Player 1 Won!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//             sendto(sockfd, "Player 1 Won!", strlen("Player 1 Won!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
//             break;
//         } else if (finish == 2) {
//             printf("-----Player 2 Won!!-----\n");
//             sendto(sockfd, "Player 2 Won!", strlen("Player 2 Won!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//             sendto(sockfd, "Player 2 Won!", strlen("Player 2 Won!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
//             break;
//         }

//         // Check for draw
//         if (count_possible_places(board) == 0) {
//             printf("-----Draw!!-----\n");
//             sendto(sockfd, "Draw!!", strlen("Draw!!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//             sendto(sockfd, "Draw!!", strlen("Draw!!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
//             break;
//         }

//         // Receive input from the client whose turn it is
//         n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL, (struct sockaddr *)&cliaddr, &len);
//         buffer[n] = '\0';

//         // Check if the input came from the correct client
//         if ((current_turn == 1 && compare_sockaddr(&cliaddr, &cliaddr2)) || 
//             (current_turn == 2 && compare_sockaddr(&cliaddr, &cliaddr1))) {
//             // Wrong client tried to make a move
//             sendto(sockfd, "It's not your turn!", strlen("It's not your turn!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr, len);
//             continue;  // Wait for the correct player's input
//         }

//         printf("Client %d sent: %s\n", current_turn, buffer);

//         // Validate input
//         if (valid(buffer)) {
//             int row = buffer[0] - '0';
//             int col = buffer[2] - '0';

//             // Check if the position is taken
//             if (isPositionTaken(board, row, col)) {
//                 sendto(sockfd, "Position taken, try again.", strlen("Position taken, try again."), MSG_CONFIRM,
//                        (current_turn == 1 ? (struct sockaddr *)&cliaddr1 : (struct sockaddr *)&cliaddr2), len);
//                 continue;
//             }

//             // Update the board
//             board[row - 1][col - 1] = (current_turn == 1) ? 'X' : 'O';

//             // Send the updated board to both clients
//             char board_str[10];
//             copy_to_str(board, board_str);
//             board_str[9] = '\0';

//             sendto(sockfd, board_str, strlen(board_str), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//             sendto(sockfd, board_str, strlen(board_str), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);

//             // Alternate turn
//             current_turn = (current_turn == 1) ? 2 : 1;

//             // Notify the next player that it's their turn
//             if (current_turn == 1) {
//                 sendto(sockfd, "Your turn", strlen("Your turn"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//             } else {
//                 sendto(sockfd, "Your turn", strlen("Your turn"), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
//             }
//         } else {
//             // Invalid input
//             sendto(sockfd, "Invalid input. Try again.", strlen("Invalid input. Try again."), MSG_CONFIRM,
//                    (current_turn == 1 ? (struct sockaddr *)&cliaddr1 : (struct sockaddr *)&cliaddr2), len);
//         }
//     }

//     close(sockfd);
//     return 0;
// }



// #include <stdio.h>
// #include <stdlib.h>
// #include <unistd.h>
// #include <string.h>
// #include <sys/types.h>
// #include <sys/socket.h>
// #include <arpa/inet.h>
// #include <netinet/in.h>
// #include <ctype.h>

// #define PORT 8080
// #define MAXLINE 1024

// // Function to compare two sockaddr_in structs
// int compare_sockaddr(struct sockaddr_in *addr1, struct sockaddr_in *addr2) {
//     return addr1->sin_addr.s_addr == addr2->sin_addr.s_addr &&
//            addr1->sin_port == addr2->sin_port;
// }

// // Function to validate the input format
// int valid(char* input) {
//     if (isdigit(input[0]) && input[1] == ' ' && isdigit(input[2])) {
//         char a = input[0];
//         char b = input[2];
//         if ((a == '1' || a == '2' || a == '3') && (b == '1' || b == '2' || b == '3')) {
//             return 1;
//         }
//         return 0;
//     }
//     return 0;
// }

// int isPositionTaken(char board[3][3], int row, int col) {
//     return board[row-1][col-1] != 'a';
// }

// void print_arr(char arr[][3]) {
//     for (int i = 0; i < 3; i++) {
//         for (int j = 0; j < 3; j++) {
//             printf("%c ", arr[i][j]);
//         }
//         printf("\n");
//     }
// }

// void clean_the_data(char arr[][3]) {
//     for (int i = 0; i < 3; i++) {
//         for (int j = 0; j < 3; j++) {
//             arr[i][j] = 'a';
//         }
//     }
// }

// int count_possible_places(char arr[][3]) {
//     int count = 0;
//     for (int i = 0; i < 3; i++) {
//         for (int j = 0; j < 3; j++) {
//             if (arr[i][j] == 'a') {
//                 count++;
//             }
//         }
//     }
//     printf("%d\n",count);
//     return count; // Return 1 if no places are left -> Draw
// }

// int game_completion(char arr[][3]) {
//     // Player 1 win conditions
//     if ((arr[0][0] == 'X' && arr[0][1] == 'X' && arr[0][2] == 'X') ||
//         (arr[1][0] == 'X' && arr[1][1] == 'X' && arr[1][2] == 'X') ||
//         (arr[2][0] == 'X' && arr[2][1] == 'X' && arr[2][2] == 'X') ||
//         (arr[0][0] == 'X' && arr[1][0] == 'X' && arr[2][0] == 'X') ||
//         (arr[0][1] == 'X' && arr[1][1] == 'X' && arr[2][1] == 'X') ||
//         (arr[0][2] == 'X' && arr[1][2] == 'X' && arr[2][2] == 'X') ||
//         (arr[0][0] == 'X' && arr[1][1] == 'X' && arr[2][2] == 'X') ||
//         (arr[0][2] == 'X' && arr[1][1] == 'X' && arr[2][0] == 'X')) {
//         return 1;  // Player 1 wins
//     }
//     // Player 2 win conditions
//     if ((arr[0][0] == 'O' && arr[0][1] == 'O' && arr[0][2] == 'O') ||
//         (arr[1][0] == 'O' && arr[1][1] == 'O' && arr[1][2] == 'O') ||
//         (arr[2][0] == 'O' && arr[2][1] == 'O' && arr[2][2] == 'O') ||
//         (arr[0][0] == 'O' && arr[1][0] == 'O' && arr[2][0] == 'O') ||
//         (arr[0][1] == 'O' && arr[1][1] == 'O' && arr[2][1] == 'O') ||
//         (arr[0][2] == 'O' && arr[1][2] == 'O' && arr[2][2] == 'O') ||
//         (arr[0][0] == 'O' && arr[1][1] == 'O' && arr[2][2] == 'O') ||
//         (arr[0][2] == 'O' && arr[1][1] == 'O' && arr[2][0] == 'O')) {
//         return 2;  // Player 2 wins
//     }
//     return 0;
// }

// char* copy_to_str(char arr[][3], char* str) {
//     int k = 0;
//     for (int i = 0; i < 3; i++) {
//         for (int j = 0; j < 3; j++) {
//             str[k++] = arr[i][j];
//         }
//     }
//     return str;
// }

// int main() {
//     int sockfd;
//     char buffer[MAXLINE];
//     char *response = "Move accepted";
//     char *taken_response = "Invalid move: Position already taken. Please try again.";
//     struct sockaddr_in servaddr, cliaddr1, cliaddr2, cliaddr;
//     int client_count = 0;
//     socklen_t len;  
//     int n;
//     int current_turn = 1; // 1 for client 1, 2 for client 2

//     char board[3][3];
//     clean_the_data(board);

//     if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
//         perror("socket creation failed");
//         exit(EXIT_FAILURE);
//     }

//     memset(&servaddr, 0, sizeof(servaddr));
//     memset(&cliaddr1, 0, sizeof(cliaddr1));
//     memset(&cliaddr2, 0, sizeof(cliaddr2));

//     servaddr.sin_family = AF_INET;
//     servaddr.sin_addr.s_addr = INADDR_ANY;
//     servaddr.sin_port = htons(PORT);

//     if (bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr)) < 0) {
//         perror("bind failed");
//         exit(EXIT_FAILURE);
//     }

//     len = sizeof(cliaddr);

//     // Wait for both clients to connect
//     while (client_count < 2) {
//         n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL, (struct sockaddr *)&cliaddr, &len);
//         buffer[n] = '\0';

//         if (client_count == 0) {
//             cliaddr1 = cliaddr;
//             client_count++;
//             printf("Client 1 connected: %s\n", buffer);
//         } else if (client_count == 1 && !compare_sockaddr(&cliaddr, &cliaddr1)) {
//             cliaddr2 = cliaddr;
//             client_count++;
//             printf("Client 2 connected: %s\n", buffer);
//         }

//         sendto(sockfd, "Connected to server", strlen("Connected to server"), MSG_CONFIRM, (struct sockaddr *)&cliaddr, len);
//     }

//     // Start the game by sending "Your turn" to Client 1
//     sendto(sockfd, "Your turn", strlen("Your turn"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//     // Main game loop
// // Main game loop
// while (1) {
//     print_arr(board);

//     // Check for game completion (win or draw)
//     int finish = game_completion(board);
//     if (finish == 1) {
//         printf("-----Player 1 Won!!-----\n");
//         sendto(sockfd, "Player 1 Won!", strlen("Player 1 Won!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//         sendto(sockfd, "Player 1 Won!", strlen("Player 1 Won!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
//         break;
//     } else if (finish == 2) {
//         printf("-----Player 2 Won!!-----\n");
//         sendto(sockfd, "Player 2 Won!", strlen("Player 2 Won!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//         sendto(sockfd, "Player 2 Won!", strlen("Player 2 Won!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
//         break;
//     }

//     // Check for draw
//     if (count_possible_places(board) == 0) {
//         printf("-----Draw!!-----\n");
//         sendto(sockfd, "Draw!!", strlen("Draw!!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//         sendto(sockfd, "Draw!!", strlen("Draw!!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
//         break;
//     }

//     // Handle current turn input
//     struct sockaddr_in current_client;
//     if (current_turn == 1) {
//         // Notify Client 1 it's their turn
//         sendto(sockfd, "Your turn", strlen("Your turn"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);

//         // Wait for Client 1 input
//         n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL, (struct sockaddr *)&current_client, &len);
//         // Check if the input came from Client 1
//         if (current_client.sin_addr.s_addr != cliaddr1.sin_addr.s_addr) {
//             // Inform the other client that it's not their turn
//             sendto(sockfd, "It's not your turn!", strlen("It's not your turn!"), MSG_CONFIRM, (struct sockaddr *)&current_client, len);
//             continue;  // Wait for the same player's input again
//         }
//     } else {
//         // Notify Client 2 it's their turn
//         sendto(sockfd, "Your turn", strlen("Your turn"), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);

//         // Wait for Client 2 input
//         n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL, (struct sockaddr *)&current_client, &len);
//         // Check if the input came from Client 2
//         if (current_client.sin_addr.s_addr != cliaddr2.sin_addr.s_addr) {
//             // Inform the other client that it's not their turn
//             sendto(sockfd, "It's not your turn!", strlen("It's not your turn!"), MSG_CONFIRM, (struct sockaddr *)&current_client, len);
//             continue;  // Wait for the same player's input again
//         }
//     }

//     buffer[n] = '\0';  // Null-terminate the input
//     printf("Client %d sent: %s\n", current_turn, buffer);

//     // Validate input
//     if (valid(buffer)) {
//         int row = buffer[0] - '0';
//         int col = buffer[2] - '0';

//         // Check if the position is taken
//         if (isPositionTaken(board, row, col)) {
//             sendto(sockfd, "Position taken, try again.", strlen("Position taken, try again."), MSG_CONFIRM,
//                    (current_turn == 1 ? (struct sockaddr *)&cliaddr1 : (struct sockaddr *)&cliaddr2), len);
//             continue;  // Wait for the same player's input again
//         }

//         // Update the board and switch turn
//         board[row - 1][col - 1] = (current_turn == 1) ? 'X' : 'O';

//         // Convert the board to a string and send to both clients
//         char board_str[10];
//         copy_to_str(board, board_str);
//         board_str[9] = '\0';

//         sendto(sockfd, board_str, strlen(board_str), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//         sendto(sockfd, board_str, strlen(board_str), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);

//         // Alternate turn
//         current_turn = (current_turn == 1) ? 2 : 1;
//     } else {
//         // Invalid input, ask for re-entry
//         sendto(sockfd, "Invalid input. Try again.", strlen("Invalid input. Try again."), MSG_CONFIRM,
//                (current_turn == 1 ? (struct sockaddr *)&cliaddr1 : (struct sockaddr *)&cliaddr2), len);
//     }
// }
//  close(sockfd);
//     return 0;
// }





// #include <stdio.h>
// #include <stdlib.h>
// #include <unistd.h>
// #include <string.h>
// #include <sys/types.h>
// #include <sys/socket.h>
// #include <arpa/inet.h>
// #include <netinet/in.h>
// #include <ctype.h>

// #define PORT 8080
// #define MAXLINE 1024

// // Function to compare two sockaddr_in structs
// int compare_sockaddr(struct sockaddr_in *addr1, struct sockaddr_in *addr2) {
//     return addr1->sin_addr.s_addr == addr2->sin_addr.s_addr &&
//            addr1->sin_port == addr2->sin_port;
// }

// // Function to validate the input format
// int valid(char* input) {
//     if (isdigit(input[0]) && input[1] == ' ' && isdigit(input[2])) {
//         char a = input[0];
//         char b = input[2];
//         if ((a == '1' || a == '2' || a == '3') && (b == '1' || b == '2' || b == '3')) {
//             return 1;
//         }
//         return 0;
//     }
//     return 0;
// }

// int isPositionTaken(char board[3][3], int row, int col) {
//     return board[row-1][col-1] != 'a';
// }

// void print_arr(char arr[][3]) {
//     for (int i = 0; i < 3; i++) {
//         for (int j = 0; j < 3; j++) {
//             printf("%c ", arr[i][j]);
//         }
//         printf("\n");
//     }
// }

// void clean_the_data(char arr[][3]) {
//     for (int i = 0; i < 3; i++) {
//         for (int j = 0; j < 3; j++) {
//             arr[i][j] = 'a';
//         }
//     }
// }

// int count_possible_places(char arr[][3]) {
//     int count = 0;
//     for (int i = 0; i < 3; i++) {
//         for (int j = 0; j < 3; j++) {
//             if (arr[i][j] == 'a') {
//                 count++;
//             }
//         }
//     }
//     printf("%d\n",count);
//     return count; // Return 1 if no places are left -> Draw
// }

// int game_completion(char arr[][3]) {
//     // Player 1 win conditions
//     if ((arr[0][0] == 'X' && arr[0][1] == 'X' && arr[0][2] == 'X') ||
//         (arr[1][0] == 'X' && arr[1][1] == 'X' && arr[1][2] == 'X') ||
//         (arr[2][0] == 'X' && arr[2][1] == 'X' && arr[2][2] == 'X') ||
//         (arr[0][0] == 'X' && arr[1][0] == 'X' && arr[2][0] == 'X') ||
//         (arr[0][1] == 'X' && arr[1][1] == 'X' && arr[2][1] == 'X') ||
//         (arr[0][2] == 'X' && arr[1][2] == 'X' && arr[2][2] == 'X') ||
//         (arr[0][0] == 'X' && arr[1][1] == 'X' && arr[2][2] == 'X') ||
//         (arr[0][2] == 'X' && arr[1][1] == 'X' && arr[2][0] == 'X')) {
//         return 1;  // Player 1 wins
//     }
//     // Player 2 win conditions
//     if ((arr[0][0] == 'O' && arr[0][1] == 'O' && arr[0][2] == 'O') ||
//         (arr[1][0] == 'O' && arr[1][1] == 'O' && arr[1][2] == 'O') ||
//         (arr[2][0] == 'O' && arr[2][1] == 'O' && arr[2][2] == 'O') ||
//         (arr[0][0] == 'O' && arr[1][0] == 'O' && arr[2][0] == 'O') ||
//         (arr[0][1] == 'O' && arr[1][1] == 'O' && arr[2][1] == 'O') ||
//         (arr[0][2] == 'O' && arr[1][2] == 'O' && arr[2][2] == 'O') ||
//         (arr[0][0] == 'O' && arr[1][1] == 'O' && arr[2][2] == 'O') ||
//         (arr[0][2] == 'O' && arr[1][1] == 'O' && arr[2][0] == 'O')) {
//         return 2;  // Player 2 wins
//     }
//     return 0;
// }

// char* copy_to_str(char arr[][3], char* str) {
//     int k = 0;
//     for (int i = 0; i < 3; i++) {
//         for (int j = 0; j < 3; j++) {
//             str[k++] = arr[i][j];
//         }
//     }
//     return str;
// }

// int main() {
//     int sockfd;
//     char buffer[MAXLINE];
//     char *response = "Move accepted";
//     char *taken_response = "Invalid move: Position already taken. Please try again.";
//     struct sockaddr_in servaddr, cliaddr1, cliaddr2, cliaddr;
//     int client_count = 0;
//     socklen_t len;  
//     int n;
//     int current_turn = 1; // 1 for client 1, 2 for client 2

//     char board[3][3];
//     clean_the_data(board);

//     if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
//         perror("socket creation failed");
//         exit(EXIT_FAILURE);
//     }

//     memset(&servaddr, 0, sizeof(servaddr));
//     memset(&cliaddr1, 0, sizeof(cliaddr1));
//     memset(&cliaddr2, 0, sizeof(cliaddr2));

//     servaddr.sin_family = AF_INET;
//     servaddr.sin_addr.s_addr = INADDR_ANY;
//     servaddr.sin_port = htons(PORT);

//     if (bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr)) < 0) {
//         perror("bind failed");
//         exit(EXIT_FAILURE);
//     }

//     len = sizeof(cliaddr);

//     // Wait for both clients to connect
//     while (client_count < 2) {
//         n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL, (struct sockaddr *)&cliaddr, &len);
//         buffer[n] = '\0';

//         if (client_count == 0) {
//             cliaddr1 = cliaddr;
//             client_count++;
//             printf("Client 1 connected: %s\n", buffer);
//         } else if (client_count == 1 && !compare_sockaddr(&cliaddr, &cliaddr1)) {
//             cliaddr2 = cliaddr;
//             client_count++;
//             printf("Client 2 connected: %s\n", buffer);
//         }

//         sendto(sockfd, "Connected to server", strlen("Connected to server"), MSG_CONFIRM, (struct sockaddr *)&cliaddr, len);
//     }

//     // Start the game by sending "Your turn" to Client 1
//     sendto(sockfd, "Your turn", strlen("Your turn"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//     // Main game loop
// // Main game loop
// while (1) {
//     print_arr(board);

//     // Check for game completion (win or draw)
//     int finish = game_completion(board);
//     if (finish == 1) {
//         printf("-----Player 1 Won!!-----\n");
//         sendto(sockfd, "Player 1 Won!", strlen("Player 1 Won!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//         sendto(sockfd, "Player 1 Won!", strlen("Player 1 Won!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
//         break;
//     } else if (finish == 2) {
//         printf("-----Player 2 Won!!-----\n");
//         sendto(sockfd, "Player 2 Won!", strlen("Player 2 Won!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//         sendto(sockfd, "Player 2 Won!", strlen("Player 2 Won!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
//         break;
//     }

//     // Check for draw
//     if (count_possible_places(board) == 0) {
//         printf("-----Draw!!-----\n");
//         sendto(sockfd, "Draw!!", strlen("Draw!!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//         sendto(sockfd, "Draw!!", strlen("Draw!!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
//         break;
//     }

//     // Handle current turn input
//     struct sockaddr_in current_client;
//     if (current_turn == 1) {
//         // Notify Client 1 it's their turn
//         sendto(sockfd, "Your turn", strlen("Your turn"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);

//         // Wait for Client 1 input
//         n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL, (struct sockaddr *)&current_client, &len);
//         // Check if the input came from Client 1
//         if (current_client.sin_addr.s_addr != cliaddr1.sin_addr.s_addr) {
//             // Inform the other client that it's not their turn
//             sendto(sockfd, "It's not your turn!", strlen("It's not your turn!"), MSG_CONFIRM, (struct sockaddr *)&current_client, len);
//             continue;  // Wait for the same player's input again
//         }
//     } else {
//         // Notify Client 2 it's their turn
//         sendto(sockfd, "Your turn", strlen("Your turn"), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);

//         // Wait for Client 2 input
//         n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL, (struct sockaddr *)&current_client, &len);
//         // Check if the input came from Client 2
//         if (current_client.sin_addr.s_addr != cliaddr2.sin_addr.s_addr) {
//             // Inform the other client that it's not their turn
//             sendto(sockfd, "It's not your turn!", strlen("It's not your turn!"), MSG_CONFIRM, (struct sockaddr *)&current_client, len);
//             continue;  // Wait for the same player's input again
//         }
//     }

//     buffer[n] = '\0';  // Null-terminate the input
//     printf("Client %d sent: %s\n", current_turn, buffer);

//     // Validate input
//     if (valid(buffer)) {
//         int row = buffer[0] - '0';
//         int col = buffer[2] - '0';

//         // Check if the position is taken
//         if (isPositionTaken(board, row, col)) {
//             sendto(sockfd, "Position taken, try again.", strlen("Position taken, try again."), MSG_CONFIRM,
//                    (current_turn == 1 ? (struct sockaddr *)&cliaddr1 : (struct sockaddr *)&cliaddr2), len);
//             continue;  // Wait for the same player's input again
//         }

//         // Update the board and switch turn
//         board[row - 1][col - 1] = (current_turn == 1) ? 'X' : 'O';

//         // Convert the board to a string and send to both clients
//         char board_str[10];
//         copy_to_str(board, board_str);
//         board_str[9] = '\0';

//         sendto(sockfd, board_str, strlen(board_str), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//         sendto(sockfd, board_str, strlen(board_str), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);

//         // Alternate turn
//         current_turn = (current_turn == 1) ? 2 : 1;
//     } else {
//         // Invalid input, ask for re-entry
//         sendto(sockfd, "Invalid input. Try again.", strlen("Invalid input. Try again."), MSG_CONFIRM,
//                (current_turn == 1 ? (struct sockaddr *)&cliaddr1 : (struct sockaddr *)&cliaddr2), len);
//     }
// }
//  close(sockfd);
//     return 0;
// }



    // Main game loop
    // while (1) {
    //     print_arr(board);

    //     // Check for game completion (win or draw)
    //     int finish = game_completion(board);
    //     if (finish == 1) {
    //         // Player 1 won
    //         printf("-----Player 1 Won!!-----\n");
    //         sendto(sockfd, "Player 1 Won!", strlen("Player 1 Won!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
    //         sendto(sockfd, "Player 1 Won!", strlen("Player 1 Won!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
    //         break;
    //     } else if (finish == 2) {
    //         // Player 2 won
    //         printf("-----Player 2 Won!!-----\n");
    //         sendto(sockfd, "Player 2 Won!", strlen("Player 2 Won!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
    //         sendto(sockfd, "Player 2 Won!", strlen("Player 2 Won!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
    //         break;
    //     }

    //     // Check for draw
    //     if (count_possible_places(board)) {
    //         printf("-----Draw!!-----\n");
    //         sendto(sockfd, "Draw!!", strlen("Draw!!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
    //         sendto(sockfd, "Draw!!", strlen("Draw!!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
    //         break;
    //     }

    //     // Receive input from the appropriate client
    //     if (current_turn == 1) {
    //         n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL, (struct sockaddr *)&cliaddr1, &len);
    //     } else {
    //         n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL, (struct sockaddr *)&cliaddr2, &len);
    //     }
    //     buffer[n] = '\0';
    //     printf("Client sent: %s\n", buffer);

    //     // Validate input format
    //     if (valid(buffer)) {
    //         int row = buffer[0] - '0';
    //         int col = buffer[2] - '0';

    //         // Check if position is already taken
    //         if (isPositionTaken(board, row, col)) {
    //             sendto(sockfd, taken_response, strlen(taken_response), MSG_CONFIRM, (current_turn == 1 ? (struct sockaddr *)&cliaddr1 : (struct sockaddr *)&cliaddr2), len);
    //             continue;
    //         }

    //         // Make the move
    //         board[row - 1][col - 1] = (current_turn == 1) ? 'X' : 'O';

    //         // Send board update to both clients
    //         char board_str[10];
    //         copy_to_str(board, board_str);
    //         board_str[9] = '\0';
    //         sendto(sockfd, board_str, strlen(board_str), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
    //         sendto(sockfd, board_str, strlen(board_str), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);

    //         // Switch turns
    //         current_turn = (current_turn == 1) ? 2 : 1;

    //         // Notify the next player that it's their turn
    //         sendto(sockfd, "Your turn", strlen("Your turn"), MSG_CONFIRM, (current_turn == 1 ? (struct sockaddr *)&cliaddr1 : (struct sockaddr *)&cliaddr2), len);
    //     }
    // }

   



// #include <stdio.h>
// #include <stdlib.h>
// #include <unistd.h>
// #include <string.h>
// #include <sys/types.h>
// #include <sys/socket.h>
// #include <arpa/inet.h>
// #include <netinet/in.h>
// #include <ctype.h>

// #define PORT 8080
// #define MAXLINE 1024

// // Function to compare two sockaddr_in structs
// int compare_sockaddr(struct sockaddr_in *addr1, struct sockaddr_in *addr2) {
//     return addr1->sin_addr.s_addr == addr2->sin_addr.s_addr &&
//            addr1->sin_port == addr2->sin_port;
// }

// // Function to validate the input format
// int valid(char* input) {
//     if (isdigit(input[0]) && input[1] == ' ' && isdigit(input[2])) {
//         char a = input[0];
//         char b = input[2];
//         if ((a == '1' || a == '2' || a == '3') && (b == '1' || b == '2' || b == '3')) {
//             return 1;
//         }
//         return 0;
//     }
//     return 0;
// }

// int check_place(int x, int y , char arr[][3], int cli){
//     if(arr[x-1][y-1]=='a'){
//         if(cli==0){
//             arr[x-1][y-1] = 'X';
//         }
//         else{
//             arr[x-1][y-1] = 'O';
//         }
//         return 1;
//     }
//     else{
//         return 0;
//     }
// }

// void clean_the_data(char arr[][3]){
//     for(int i=0;i<3;i++){
//         for(int j=0;j<3;j++){
//             arr[i][j]='a';
//         }
//     }
// }

// int count_possible_places(char arr[][3]){
//     int count=0;
//     for(int i=0;i<3;i++){
//         for(int j=0;j<3;j++){
//             if(arr[i][j]=='a'){
//                 count++;
//             }
//         }
//     }
//     printf("%d\n",count);
//     if(count==0){
//         return 1; // No places left -> Draw
//     }
//     return 0;
// }

// // Function to check if position is already taken
// int isPositionTaken(char board[3][3], int row, int col) {
//     return board[row-1][col-1] != 'a';
// }

// void print_arr(char arr[][3]){
//     for(int i=0;i<3;i++){
//         for(int j=0;j<3;j++){
//             printf("%c ",arr[i][j]);
//         }
//         printf("\n");
//     }
// }

// int game_completion(char arr[][3]){
//     // player 1
//     if((arr[0][0]=='X' && arr[0][1]=='X' && arr[0][2]=='X') || (arr[1][0]=='X' && arr[1][1]=='X' && arr[1][2]=='X') || (arr[2][0]=='X' && arr[2][1]=='X' && arr[2][2]=='X') || (arr[0][0]=='X' && arr[1][0]=='X' && arr[2][0]=='X') || (arr[0][1]=='X' && arr[1][1]=='X' && arr[2][1]=='X') || (arr[0][2]=='X' && arr[1][2]=='X' && arr[2][2]=='X') || (arr[0][0]=='X' && arr[1][1]=='X' && arr[2][2]=='X') || (arr[0][2]=='X' && arr[1][1]=='X' && arr[2][0]=='X')){
//         return 1;
//     }
//     // player 2
//     else if((arr[0][0]=='O' && arr[0][1]=='O' && arr[0][2]=='O') || (arr[1][0]=='O' && arr[1][1]=='O' && arr[1][2]=='O') || (arr[2][0]=='O' && arr[2][1]=='O' && arr[2][2]=='O')|| (arr[0][0]=='O' && arr[1][0]=='O' && arr[2][0]=='O') || (arr[0][1]=='O' && arr[1][1]=='O' && arr[2][1]=='O') || (arr[0][2]=='O' && arr[1][2]=='O' && arr[2][2]=='O') || (arr[0][0]=='O' && arr[1][1]=='O' && arr[2][2]=='O') || (arr[0][2]=='O' && arr[1][1]=='O' && arr[2][0]=='O')){
//         return 2;
//     }
//     else{
//         return 0;
//     }
// }
// char* copy_to_str(char arr[][3],char* str){
//     int k=0;
//     for(int i=0;i<3;i++){
//         for(int j=0;j<3;j++){
//             str[k] = arr[i][j];
//             k++;
//         }
//     }
//     return str;
// }


// int main() {
//     int sockfd;
//     char buffer[MAXLINE];
//     char *response = "Move accepted";
//     char *taken_response = "Invalid move: Position already taken. Please try again.";
//     struct sockaddr_in servaddr, cliaddr1, cliaddr2, cliaddr;
//     int client_count = 0;
//     socklen_t len;  // Change `int len` to `socklen_t len`
//     int n;
//     int client1_active = 1, client2_active = 1;
//     int current_turn = 1;

//     char board[3][3];
//     for(int i=0; i<3; i++) {
//         for(int j=0; j<3; j++) {
//             board[i][j] = 'a';
//         }
//     }

//     if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
//         perror("socket creation failed");
//         exit(EXIT_FAILURE);
//     }

//     memset(&servaddr, 0, sizeof(servaddr));
//     memset(&cliaddr1, 0, sizeof(cliaddr1));
//     memset(&cliaddr2, 0, sizeof(cliaddr2));

//     servaddr.sin_family = AF_INET;
//     servaddr.sin_addr.s_addr = INADDR_ANY;
//     servaddr.sin_port = htons(PORT);

//     if (bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr)) < 0) {
//         perror("bind failed");
//         exit(EXIT_FAILURE);
//     }

//     len = sizeof(cliaddr);  // Initialize len as `socklen_t`

//     // Client connection code remains the same...
//     while (client_count < 2) {
//         n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL, (struct sockaddr *)&cliaddr, &len);
//         buffer[n] = '\0';

//         if (client_count == 0) {
//             cliaddr1 = cliaddr;
//             client_count++;
//             printf("Client 1 connected: %s\n", buffer);
//         } else if (client_count == 1 && !compare_sockaddr(&cliaddr, &cliaddr1)) {
//             cliaddr2 = cliaddr;
//             client_count++;
//             printf("Client 2 connected: %s\n", buffer);
//         }

//         sendto(sockfd, "Connected to server", strlen("Connected to server"), 
//                MSG_CONFIRM, (struct sockaddr *)&cliaddr, len);
//     }

//     sendto(sockfd, "Your turn", strlen("Your turn"), MSG_CONFIRM, 
//            (struct sockaddr *)&cliaddr1, len);

//     while (client1_active || client2_active) {
//         print_arr(board);

//         // Check for game completion (win or draw)
//         int finish = game_completion(board);
//         if (finish == 1) {
//             // Player 1 won
//             printf("-----Player 1 Won!!-----\n");
//             sendto(sockfd, "Player 1 Won!", strlen("Player 1 Won!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//             sendto(sockfd, "Player 1 Won!", strlen("Player 1 Won!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
//             break;
//         } else if (finish == 2) {
//             // Player 2 won
//             printf("-----Player 2 Won!!-----\n");
//             sendto(sockfd, "Player 2 Won!", strlen("Player 2 Won!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//             sendto(sockfd, "Player 2 Won!", strlen("Player 2 Won!"), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
//             break;
//         }

//         // Check for draw
//         if (count_possible_places(board)) {
//             printf("------DRAW------\n");
//             sendto(sockfd, "The game is a draw", strlen("The game is a draw"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//             sendto(sockfd, "The game is a draw", strlen("The game is a draw"), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
//             break;
//         }

//         n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL, (struct sockaddr *)&cliaddr, &len);
//         buffer[n] = '\0';

//         if (current_turn == 1 && compare_sockaddr(&cliaddr, &cliaddr1)) {
//             while (1) {
//                 if (!valid(buffer)) {
//                     printf("Invalid input format from Client 1: %s\n", buffer);
//                     sendto(sockfd, "Invalid input", strlen("Invalid input"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//                 } else {
//                     int row = buffer[0] - '0';
//                     int col = buffer[2] - '0';
//                     if (isPositionTaken(board, row, col)) {
//                         printf("Position already taken: %d %d\n", row, col);
//                         sendto(sockfd, taken_response, strlen(taken_response), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//                     } else {
//                         board[row-1][col-1] = 'X';  // Mark position for player 1
//                         break;
//                     }
//                 }
//                 n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL, (struct sockaddr *)&cliaddr1, &len);
//                 buffer[n] = '\0';
//             }

//             // Send board to both clients after move
//             char board_str[10] = {0};
//             copy_to_str(board, board_str);
//             sendto(sockfd, board_str, strlen(board_str), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//             sendto(sockfd, board_str, strlen(board_str), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);

//             sendto(sockfd, response, strlen(response), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//             sendto(sockfd, "Your turn", strlen("Your turn"), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
//             current_turn = 2;
//         } else if (current_turn == 2 && compare_sockaddr(&cliaddr, &cliaddr2)) {
//             while (1) {
//                 if (!valid(buffer)) {
//                     printf("Invalid input format from Client 2: %s\n", buffer);
//                     sendto(sockfd, "Invalid input", strlen("Invalid input"), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
//                 } else {
//                     int row = buffer[0] - '0';
//                     int col = buffer[2] - '0';
//                     if (isPositionTaken(board, row, col)) {
//                         printf("Position already taken: %d %d\n", row, col);
//                         sendto(sockfd, taken_response, strlen(taken_response), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
//                     } else {
//                         board[row-1][col-1] = 'O';  // Mark position for player 2
//                         break;
//                     }
//                 }
//                 n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL, (struct sockaddr *)&cliaddr2, &len);
//                 buffer[n] = '\0';
//             }

//             // Send board to both clients after move
//             char board_str[10] = {0};
//             copy_to_str(board, board_str);
//             sendto(sockfd, board_str, strlen(board_str), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//             sendto(sockfd, board_str, strlen(board_str), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);

//             sendto(sockfd, response, strlen(response), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
//             sendto(sockfd, "Your turn", strlen("Your turn"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//             current_turn = 1;
//         } else {
//             printf("Ignoring message from wrong client.\n");
//         }
//     }

//     printf("Both clients have exited. Server shutting down.\n");
//     close(sockfd);
//     return 0;
// }

// int main() {
//     int sockfd;
//     char buffer[MAXLINE];
//     char *response = "Move accepted";
//     char *taken_response = "Invalid move: Position already taken. Please try again.";
//     struct sockaddr_in servaddr, cliaddr1, cliaddr2, cliaddr;
//     int client_count = 0;
//     socklen_t len;  // Change `int len` to `socklen_t len`
//     int n;
//     int client1_active = 1, client2_active = 1;
//     int current_turn = 1;
//     int soc_1 , soc_2;
//     // Initialize game board (0 = empty, 1 = X, 2 = O)
//     char board[3][3];
//     for(int i=0;i<3;i++){
//         for(int j=0;j<3;j++){
//             board[i][j] = 'a';
//         }
//     }

//     // Create socket and setup code remains the same...
//     if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
//         perror("socket creation failed");
//         exit(EXIT_FAILURE);
//     }

//     memset(&servaddr, 0, sizeof(servaddr));
//     memset(&cliaddr1, 0, sizeof(cliaddr1));
//     memset(&cliaddr2, 0, sizeof(cliaddr2));

//     servaddr.sin_family = AF_INET;
//     servaddr.sin_addr.s_addr = INADDR_ANY;
//     servaddr.sin_port = htons(PORT);

//     if (bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr)) < 0) {
//         perror("bind failed");
//         exit(EXIT_FAILURE);
//     }

//     len = sizeof(cliaddr);  // Initialize len as `socklen_t`

//     // Client connection code remains the same...
//     while (client_count < 2) {
//         n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL, (struct sockaddr *)&cliaddr, &len);
//         buffer[n] = '\0';

//         if (client_count == 0) {
//             cliaddr1 = cliaddr;
//             client_count++;
//             printf("Client 1 connected: %s\n", buffer);
//         } else if (client_count == 1 && !compare_sockaddr(&cliaddr, &cliaddr1)) {
//             cliaddr2 = cliaddr;
//             client_count++;
//             printf("Client 2 connected: %s\n", buffer);
//         }
//         sendto(sockfd, "Connected to server", strlen("Connected to server"), 
//                MSG_CONFIRM, (struct sockaddr *)&cliaddr, len);
//     }

//     sendto(sockfd, "Your turn", strlen("Your turn"), MSG_CONFIRM, 
//            (struct sockaddr *)&cliaddr1, len);

//     while (client1_active || client2_active) {
//         print_arr(board);
//         int finish = game_completion(board);
        
//         // if(finish!=0){
//         //     if(finish == 1){
//         //          printf("-----Player 1 Won!!-----\n");
//         //          break;
//         //     }
//         //     else if(finish == 2){
//         //          printf("-----Player 2 Won!!-----\n");
//         //          break;
//         //     }
//         // }
//         if(count_possible_places(board)){
//             printf("------DRAW------\n");
//             // sendto(sockfd, "The game is a draw", strlen("The game is a draw"), MSG_CONFIRM, 
//             //    (struct sockaddr *)&cliaddr1, len);
//             // sendto(sockfd, "The game is a draw", strlen("The game is a draw"), MSG_CONFIRM, 
//             //    (struct sockaddr *)&cliaddr2, len);
//             break;
//         }
//         n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL, (struct sockaddr *)&cliaddr, &len);
//         buffer[n] = '\0';
//         // print_arr(board);
//         if (current_turn == 1 && compare_sockaddr(&cliaddr, &cliaddr1)) {
//             soc_1 = sockfd;
//             while (1) {
//                 if (!valid(buffer)) {
//                     printf("Invalid input format from Client 1: %s\n", buffer);
//                     sendto(sockfd, "Invalid input. Please enter in format 'digit space digit' (e.g., '1 2')", 
//                            strlen("Invalid input. Please enter in format 'digit space digit' (e.g., '1 2')"), 
//                            MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//                 } else {
//                     int row = buffer[0] - '0';
//                     int col = buffer[2] - '0';
//                     if (isPositionTaken(board, row, col)) {
//                         printf("Position already taken: %d %d\n", row, col);
//                         sendto(sockfd, taken_response, strlen(taken_response), 
//                                MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//                     } else {
//                         board[row-1][col-1] = 'X';  // Mark position for player 1
//                         break;
//                     }
//                 }
//                 n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL, 
//                             (struct sockaddr *)&cliaddr1, &len);
//                 buffer[n] = '\0';
//             }
            
//             if (strcmp(buffer, "exit") == 0) {
//                 client1_active = 0;
//                 printf("Client 1 has exited.\n");
//             } 
//             // else if(){}
//             else {
//                 printf("Client 1: %s\n", buffer);
//                 sendto(sockfd, response, strlen(response), MSG_CONFIRM, 
//                        (struct sockaddr *)&cliaddr1, len);
//                 sendto(sockfd, "Your turn", strlen("Your turn"), MSG_CONFIRM, 
//                        (struct sockaddr *)&cliaddr2, len);
//                 current_turn = 2;
//             }
//         } else if (current_turn == 2 && compare_sockaddr(&cliaddr, &cliaddr2)) {
//            soc_2 = sockfd;
//             while (1) {
//                 if (!valid(buffer)) {
//                     printf("Invalid input format from Client 2: %s\n", buffer);
//                     sendto(sockfd, "Invalid input. Please enter in format 'digit space digit' (e.g., '1 2')", 
//                            strlen("Invalid input. Please enter in format 'digit space digit' (e.g., '1 2')"), 
//                            MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
//                 } else {
//                     int row = buffer[0] - '0';
//                     int col = buffer[2] - '0';
//                     if (isPositionTaken(board, row, col)) {
//                         printf("Position already taken: %d %d\n", row, col);
//                         sendto(sockfd, taken_response, strlen(taken_response), 
//                                MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
//                     } else {
//                         board[row-1][col-1] = 'O';  // Mark position for player 2
//                         break;
//                     }
//                 }
//                 n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL, 
//                             (struct sockaddr *)&cliaddr2, &len);
//                 buffer[n] = '\0';
//             }

//             if (strcmp(buffer, "exit") == 0) {
//                 client2_active = 0;
//                 printf("Client 2 has exited.\n");
//             } else {
//                 printf("Client 2: %s\n", buffer);
//                 sendto(sockfd, response, strlen(response), MSG_CONFIRM, 
//                        (struct sockaddr *)&cliaddr2, len);
//                 sendto(sockfd, "Your turn", strlen("Your turn"), MSG_CONFIRM, 
//                        (struct sockaddr *)&cliaddr1, len);
//                 current_turn = 1;
//             }
//         } else {
//             printf("Ignoring message from wrong client.\n");
//         }
//     }

//     printf("Both clients have exited. Server shutting down.\n");
//     close(sockfd);
//     return 0;
// }





// #include <stdio.h>
// #include <stdlib.h>
// #include <unistd.h>
// #include <string.h>
// #include <sys/types.h>
// #include <sys/socket.h>
// #include <arpa/inet.h>
// #include <netinet/in.h>
// #include <ctype.h>

// #define PORT 8080
// #define MAXLINE 1024

// // Function to compare two sockaddr_in structs
// int compare_sockaddr(struct sockaddr_in *addr1, struct sockaddr_in *addr2) {
//     return addr1->sin_addr.s_addr == addr2->sin_addr.s_addr &&
//            addr1->sin_port == addr2->sin_port;
// }

// // Function to validate the input format
// int valid(char* input) {
//     if (isdigit(input[0]) && input[1] == ' ' && isdigit(input[2])) {
//         char a = input[0];
//         char b = input[2];
//         if ((a == '1' || a == '2' || a == '3') && (b == '1' || b == '2' || b == '3')) {
//             return 1;
//         }
//         return 0;
//     }
//     return 0;
// }

// // Function to check if position is already taken
// int isPositionTaken(int board[3][3], int row, int col) {
//     return board[row-1][col-1] != 0;
// }

// int main() {
//     int sockfd;
//     char buffer[MAXLINE];
//     char *response = "Move accepted";
//     char *taken_response = "Invalid move: Position already taken. Please try again.";
//     struct sockaddr_in servaddr, cliaddr1, cliaddr2, cliaddr;
//     int client_count = 0;
//     int  n;
//     socklen_t len;
//     int client1_active = 1, client2_active = 1;
//     int current_turn = 1;
    
//     // Initialize game board (0 = empty, 1 = X, 2 = O)
//     int board[3][3] = {{0}};

//     // Create socket and setup code remains the same...
//     if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
//         perror("socket creation failed");
//         exit(EXIT_FAILURE);
//     }

//     memset(&servaddr, 0, sizeof(servaddr));
//     memset(&cliaddr1, 0, sizeof(cliaddr1));
//     memset(&cliaddr2, 0, sizeof(cliaddr2));

//     servaddr.sin_family = AF_INET;
//     servaddr.sin_addr.s_addr = INADDR_ANY;
//     servaddr.sin_port = htons(PORT);

//     if (bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr)) < 0) {
//         perror("bind failed");
//         exit(EXIT_FAILURE);
//     }

//     len = sizeof(cliaddr);

//     // Client connection code remains the same...
//     while (client_count < 2) {
//         n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL, (struct sockaddr *)&cliaddr, &len);
//         buffer[n] = '\0';

//         if (client_count == 0) {
//             cliaddr1 = cliaddr;
//             client_count++;
//             printf("Client 1 connected: %s\n", buffer);
//         } else if (client_count == 1 && !compare_sockaddr(&cliaddr, &cliaddr1)) {
//             cliaddr2 = cliaddr;
//             client_count++;
//             printf("Client 2 connected: %s\n", buffer);
//         }
//         sendto(sockfd, "Connected to server", strlen("Connected to server"), 
//                MSG_CONFIRM, (struct sockaddr *)&cliaddr, len);
//     }

//     sendto(sockfd, "Your turn", strlen("Your turn"), MSG_CONFIRM, 
//            (struct sockaddr *)&cliaddr1, len);

//     while (client1_active || client2_active) {
//         n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL, (struct sockaddr *)&cliaddr, &len);
//         buffer[n] = '\0';

//         if (current_turn == 1 && compare_sockaddr(&cliaddr, &cliaddr1)) {
//             while (1) {
//                 if (!valid(buffer)) {
//                     printf("Invalid input format from Client 1: %s\n", buffer);
//                     sendto(sockfd, "Invalid input. Please enter in format 'digit space digit' (e.g., '1 2')", 
//                            strlen("Invalid input. Please enter in format 'digit space digit' (e.g., '1 2')"), 
//                            MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//                 } else {
//                     int row = buffer[0] - '0';
//                     int col = buffer[2] - '0';
//                     if (isPositionTaken(board, row, col)) {
//                         printf("Position already taken: %d %d\n", row, col);
//                         sendto(sockfd, taken_response, strlen(taken_response), 
//                                MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//                     } else {
//                         board[row-1][col-1] = 1;  // Mark position for player 1
//                         break;
//                     }
//                 }
//                 n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL, 
//                             (struct sockaddr *)&cliaddr1, len);
//                 buffer[n] = '\0';
//             }

//             if (strcmp(buffer, "exit") == 0) {
//                 client1_active = 0;
//                 printf("Client 1 has exited.\n");
//             } else {
//                 printf("Client 1: %s\n", buffer);
//                 sendto(sockfd, response, strlen(response), MSG_CONFIRM, 
//                        (struct sockaddr *)&cliaddr1, len);
//                 sendto(sockfd, "Your turn", strlen("Your turn"), MSG_CONFIRM, 
//                        (struct sockaddr *)&cliaddr2, len);
//                 current_turn = 2;
//             }
//         } else if (current_turn == 2 && compare_sockaddr(&cliaddr, &cliaddr2)) {
//             while (1) {
//                 if (!valid(buffer)) {
//                     printf("Invalid input format from Client 2: %s\n", buffer);
//                     sendto(sockfd, "Invalid input. Please enter in format 'digit space digit' (e.g., '1 2')", 
//                            strlen("Invalid input. Please enter in format 'digit space digit' (e.g., '1 2')"), 
//                            MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
//                 } else {
//                     int row = buffer[0] - '0';
//                     int col = buffer[2] - '0';
//                     if (isPositionTaken(board, row, col)) {
//                         printf("Position already taken: %d %d\n", row, col);
//                         sendto(sockfd, taken_response, strlen(taken_response), 
//                                MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
//                     } else {
//                         board[row-1][col-1] = 2;  // Mark position for player 2
//                         break;
//                     }
//                 }
//                 n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL, 
//                             (struct sockaddr *)&cliaddr2, len);
//                 buffer[n] = '\0';
//             }

//             if (strcmp(buffer, "exit") == 0) {
//                 client2_active = 0;
//                 printf("Client 2 has exited.\n");
//             } else {
//                 printf("Client 2: %s\n", buffer);
//                 sendto(sockfd, response, strlen(response), MSG_CONFIRM, 
//                        (struct sockaddr *)&cliaddr2, len);
//                 sendto(sockfd, "Your turn", strlen("Your turn"), MSG_CONFIRM, 
//                        (struct sockaddr *)&cliaddr1, len);
//                 current_turn = 1;
//             }
//         } else {
//             printf("Ignoring message from wrong client.\n");
//         }
//     }

//     printf("Both clients have exited. Server shutting down.\n");
//     close(sockfd);
//     return 0;
// }




// #include <stdio.h>
// #include <stdlib.h>
// #include <unistd.h>
// #include <string.h>
// #include <sys/types.h>
// #include <sys/socket.h>
// #include <arpa/inet.h>
// #include <netinet/in.h>
// #include <ctype.h>  // Include ctype.h for isdigit

// #define PORT 8080
// #define MAXLINE 1024

// // Function to compare two sockaddr_in structs
// int compare_sockaddr(struct sockaddr_in *addr1, struct sockaddr_in *addr2) {
//     return addr1->sin_addr.s_addr == addr2->sin_addr.s_addr &&
//            addr1->sin_port == addr2->sin_port;
// }

// // Function to validate the input format
// int valid(char* input) {
//     if (isdigit(input[0]) && input[1] == ' ' && isdigit(input[2])) {
//         char a = input[0];
//         char b = input[2];
//         if ((a == '1' || a == '2' || a == '3') && (b == '1' || b == '2' || b == '3')) {
//             return 1;
//         }
//         return 0;
//     }
//     return 0;
// }

// int main() {
//     int sockfd;
//     char buffer[MAXLINE];
//     char *response = "Message received by server";
//     struct sockaddr_in servaddr, cliaddr1, cliaddr2, cliaddr;
//     int client_count = 0;
//     int len, n;
//     int client1_active = 1, client2_active = 1;
//     int current_turn = 1; // 1 for client 1's turn, 2 for client 2's turn

//     // Creating socket file descriptor
//     if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
//         perror("socket creation failed");
//         exit(EXIT_FAILURE);
//     }

//     memset(&servaddr, 0, sizeof(servaddr));
//     memset(&cliaddr1, 0, sizeof(cliaddr1));
//     memset(&cliaddr2, 0, sizeof(cliaddr2));

//     // Filling server information
//     servaddr.sin_family = AF_INET;
//     servaddr.sin_addr.s_addr = INADDR_ANY;
//     servaddr.sin_port = htons(PORT);

//     // Bind the socket with the server address
//     if (bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr)) < 0) {
//         perror("bind failed");
//         exit(EXIT_FAILURE);
//     }

//     len = sizeof(cliaddr);

//     // Wait for two clients to connect
//     while (client_count < 2) {
//         n = recvfrom(sockfd, (char *)buffer, MAXLINE, MSG_WAITALL, (struct sockaddr *)&cliaddr, &len);
//         buffer[n] = '\0';

//         if (client_count == 0) {
//             // First client connection
//             cliaddr1 = cliaddr;
//             client_count++;
//             printf("Client 1 connected: %s\n", buffer);
//         } else if (client_count == 1 && !compare_sockaddr(&cliaddr, &cliaddr1)) {
//             // Second client connection
//             cliaddr2 = cliaddr;
//             client_count++;
//             printf("Client 2 connected: %s\n", buffer);
//         }
//         sendto(sockfd, (const char *)"Connected to server", strlen("Connected to server"), MSG_CONFIRM, (struct sockaddr *)&cliaddr, len);
//     }

//     // Notify client 1 to start
//     sendto(sockfd, (const char *)"Your turn", strlen("Your turn"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);

//     // Now we have two clients connected, start alternating communication
//     while (client1_active || client2_active) {
//         // Wait for a message, but process only from the current turn client
//         n = recvfrom(sockfd, (char *)buffer, MAXLINE, MSG_WAITALL, (struct sockaddr *)&cliaddr, &len);
//        buffer[n]='\0';
//         if (current_turn == 1 && compare_sockaddr(&cliaddr, &cliaddr1)) {
//     // It's client 1's turn, and message is from client 1
//             while (1) {
//                 if (valid(buffer)) {
//                     break;  // Exit the loop if the input is valid
//                 }
//                 // Input is invalid, ask client 1 for valid input
//                 printf("Invalid input from Client 1: %s\n", buffer);
//                 sendto(sockfd, (const char *)"Invalid input. Please enter in format 'digit space digit' (e.g., '1 2')", 
//                     strlen("Invalid input. Please enter in format 'digit space digit' (e.g., '1 2')"), 
//                     MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
                
//                 // Wait for valid input from client 1 again
//                 n = recvfrom(sockfd, (char *)buffer, MAXLINE, MSG_WAITALL, (struct sockaddr *)&cliaddr1, &len);
//                 buffer[n] = '\0';
//             }

//             if (strcmp(buffer, "exit") == 0) {
//                 client1_active = 0;
//                 printf("Client 1 has exited.\n");
//             } else {
//                 printf("Client 1: %s\n", buffer);
//                 sendto(sockfd, (const char *)response, strlen(response), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//                 // Notify client 2 for its turn
//                 sendto(sockfd, (const char *)"Your turn", strlen("Your turn"), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
//                 current_turn = 2; // Now it's client 2's turn
//             }
//         } 

//         else if (current_turn == 2 && compare_sockaddr(&cliaddr, &cliaddr2)) {
//             // It's client 2's turn, and message is from client 2
//             while (1) {
//                 if (valid(buffer)) {
//                     break;  // Exit the loop if the input is valid
//                 }
//                 // Input is invalid, ask client 2 for valid input
//                 printf("Invalid input from Client 2: %s\n", buffer);
//                 sendto(sockfd, (const char *)"Invalid input. Please enter in format 'digit space digit' (e.g., '1 2')", 
//                     strlen("Invalid input. Please enter in format 'digit space digit' (e.g., '1 2')"), 
//                     MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
                
//                 // Wait for valid input from client 2 again
//                 n = recvfrom(sockfd, (char *)buffer, MAXLINE, MSG_WAITALL, (struct sockaddr *)&cliaddr2, &len);
//                 buffer[n] = '\0';
//             }

//             if (strcmp(buffer, "exit") == 0) {
//                 client2_active = 0;
//                 printf("Client 2 has exited.\n");
//             } else {
//                 printf("Client 2: %s\n", buffer);
//                 sendto(sockfd, (const char *)response, strlen(response), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
//                 // Notify client 1 for its turn
//                 sendto(sockfd, (const char *)"Your turn", strlen("Your turn"), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//                 current_turn = 1; // Now it's client 1's turn
//             }
//         }

//         else {
//             // Discard message from the wrong client
//             printf("Ignoring message from the wrong client.\n");
//         }
        
//     }

//     printf("Both clients have exited. Server shutting down.\n");
//     close(sockfd);
//     return 0;
// }
