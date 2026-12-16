#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <ctype.h>
#include <sys/select.h>

#define PORT 8080
#define MAXLINE 1024

void clearInputBuffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

int valid(char* input) {
    if (strlen(input) != 3) return 0;
    if (isdigit(input[0]) && input[1] == ' ' && isdigit(input[2])) {
        char a = input[0];
        char b = input[2];
        if ((a == '1' || a == '2' || a == '3') && 
            (b == '1' || b == '2' || b == '3')) {
            return 1;
        }
    }
    return 0;
}

void getValidInput(char* message) {
    while (1) {
        printf("Enter your move (format: 'row col', e.g., '1 2'): ");
        fflush(stdout);
        
        if (fgets(message, MAXLINE, stdin) != NULL) {
            message[strcspn(message, "\n")] = 0;
            
            if (strcmp(message, "exit") == 0) {
                return;
            }
            
            if (valid(message)) {
                return;
            }
            
            printf("Invalid input! Please enter two digits (1-3) separated by a space (e.g., '1 2')\n");
        }
    }
}

int is_game_over(const char* message) {
    return (strstr(message, "Won!") != NULL || 
            strstr(message, "Draw") != NULL);
}

void print_board(char* board) {
    printf("\nCurrent Board:\n");
    for (int i = 0; i < 9; i++) {
        if (i % 3 == 0 && i > 0) {
            printf("\n");
        }
        char symbol = board[i];
        if (symbol == 'a') symbol = '_';  // Replace 'a' with '_' for empty spaces
        printf("%c ", symbol);
    }
    printf("\n\n");
}

void ask_replay(int sockfd, struct sockaddr_in *servaddr, socklen_t len) {
    char response[MAXLINE];

    while (1) {
        printf("Do you want to play again? (yes/no): ");
        fflush(stdout);

        if (fgets(response, MAXLINE, stdin) != NULL) {
            response[strcspn(response, "\n")] = 0;

            if (strcmp(response, "yes") == 0 || strcmp(response, "no") == 0) {
                // Send the response to the server
                sendto(sockfd, response, strlen(response),
                       MSG_CONFIRM, (const struct sockaddr *)servaddr, len);

                // Break out of the loop if a valid response was given
                return;
            }
        }

        printf("Invalid response. Please type 'yes' or 'no'.\n");
    }
}

int main() {
    int sockfd;
    char buffer[MAXLINE];
    char message[MAXLINE];
    struct sockaddr_in servaddr;

    // Create socket
    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("socket creation failed");
        exit(EXIT_FAILURE);
    }

    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(PORT);
    servaddr.sin_addr.s_addr = INADDR_ANY;

    socklen_t len = sizeof(servaddr);

    // Send initial connection message
    printf("Connecting to server...\n");
    sendto(sockfd, "Client connected", strlen("Client connected"),
           MSG_CONFIRM, (const struct sockaddr *)&servaddr, sizeof(servaddr));

    // Receive connection confirmation
    int n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL,
                     (struct sockaddr *)&servaddr, &len);
    buffer[n] = '\0';
    printf("Server: %s\n", buffer);

    fd_set read_fds;
    struct timeval timeout;

    // Main game loop (handles game over and replay logic)
    while (1) {
        while (1) {
            FD_ZERO(&read_fds);
            FD_SET(sockfd, &read_fds);  // Monitor socket for incoming messages
            FD_SET(STDIN_FILENO, &read_fds);  // Monitor stdin for user input

            // Set timeout to null for blocking select()
            timeout.tv_sec = 0;
            timeout.tv_usec = 500000;  // Adjust this as needed

            int activity = select(sockfd + 1, &read_fds, NULL, NULL, &timeout);

            if (activity < 0) {
                perror("select error");
                close(sockfd);
                exit(EXIT_FAILURE);
            }

            // If data is available from the server
            if (FD_ISSET(sockfd, &read_fds)) {
                n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL,
                             (struct sockaddr *)&servaddr, &len);
                buffer[n] = '\0';

                // Check for game over
                if (is_game_over(buffer)) {
                    printf("\n======================\n");
                    printf("Game Over!\n");
                    printf("%s\n", buffer);  // Show who won or if it's a draw
                    printf("======================\n");
                    break;  // Exit the inner loop to handle replay
                }

                // Display the board update
                if (buffer[0] == 'X' || buffer[0] == 'O' || buffer[0] == 'a') {
                    print_board(buffer);
                    continue;
                }

                // Check if it's the player's turn
                if (strncmp(buffer, "Your turn", 9) == 0) {
                    printf("Your turn!\n");
                } 
                else if(strcmp(buffer,"exit")==0){
                    printf("exiting.....\n");
                    close(sockfd);
                    exit(0);
                }
                else {
                    // Show any other server message
                    printf("Server: %s\n", buffer);
                }
            }

            // If user input is available
            if (FD_ISSET(STDIN_FILENO, &read_fds)) {
                getValidInput(message);

                if (strcmp(message, "exit") == 0) {
                    printf("Exiting game...\n");
                    close(sockfd);
                    return 0;
                }

                // Send move to server
                sendto(sockfd, message, strlen(message),
                       MSG_CONFIRM, (const struct sockaddr *)&servaddr, sizeof(servaddr));
            }
        }

        // After the game ends, ask if the player wants to replay
        ask_replay(sockfd, &servaddr, len);

        // Wait for server response (whether to replay or end)
        n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL,
                     (struct sockaddr *)&servaddr, &len);
        buffer[n] = '\0';

        if (strcmp(buffer, "exit") == 0 || strcmp(buffer, "Thank you for playing! Goodbye.") == 0) {
            printf("Thanks for playing\n");  // Server says game is over
            close(sockfd);
            exit(0);
        }

        if (strcmp(buffer, "Starting new game!") == 0) {
            printf("\n======================\n");
            printf("New Game Starting!\n");
            printf("======================\n");
            continue;  // Start the game again
        }
    }

    close(sockfd);
    return 0;
}



// #include <stdio.h>
// #include <stdlib.h>
// #include <unistd.h>
// #include <string.h>
// #include <sys/types.h>
// #include <sys/socket.h>
// #include <arpa/inet.h>
// #include <netinet/in.h>
// #include <ctype.h>
// #include <sys/select.h>

// #define PORT 8080
// #define MAXLINE 1024

// void clearInputBuffer() {
//     int c;
//     while ((c = getchar()) != '\n' && c != EOF);
// }

// int valid(char* input) {
//     if (strlen(input) != 3) return 0;
//     if (isdigit(input[0]) && input[1] == ' ' && isdigit(input[2])) {
//         char a = input[0];
//         char b = input[2];
//         if ((a == '1' || a == '2' || a == '3') && 
//             (b == '1' || b == '2' || b == '3')) {
//             return 1;
//         }
//     }
//     return 0;
// }

// void getValidInput(char* message) {
//     while (1) {
//         printf("Enter your move (format: 'row col', e.g., '1 2'): ");
//         fflush(stdout);
        
//         if (fgets(message, MAXLINE, stdin) != NULL) {
//             message[strcspn(message, "\n")] = 0;
            
//             if (strcmp(message, "exit") == 0) {
//                 return;
//             }
            
//             if (valid(message)) {
//                 return;
//             }
            
//             printf("Invalid input! Please enter two digits (1-3) separated by a space (e.g., '1 2')\n");
//         }
//     }
// }

// int is_game_over(const char* message) {
//     return (strstr(message, "Won!") != NULL || 
//             strstr(message, "Draw") != NULL);
// }

// void print_board(char* board) {
//     printf("\nCurrent Board:\n");
//     for (int i = 0; i < 9; i++) {
//         if (i % 3 == 0 && i > 0) {
//             printf("\n");
//         }
//         char symbol = board[i];
//         if (symbol == 'a') symbol = '_';  // Replace 'a' with '_' for empty spaces
//         printf("%c ", symbol);
//     }
//     printf("\n\n");
// }

// int main() {
//     int sockfd;
//     char buffer[MAXLINE];
//     char message[MAXLINE];
//     struct sockaddr_in servaddr;

//     // Create socket
//     if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
//         perror("socket creation failed");
//         exit(EXIT_FAILURE);
//     }

//     memset(&servaddr, 0, sizeof(servaddr));
//     servaddr.sin_family = AF_INET;
//     servaddr.sin_port = htons(PORT);
//     servaddr.sin_addr.s_addr = INADDR_ANY;

//     socklen_t len = sizeof(servaddr);

//     // Send initial connection message
//     printf("Connecting to server...\n");
//     sendto(sockfd, "Client connected", strlen("Client connected"),
//            MSG_CONFIRM, (const struct sockaddr *)&servaddr, sizeof(servaddr));

//     // Receive connection confirmation
//     int n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL,
//                      (struct sockaddr *)&servaddr, &len);
//     buffer[n] = '\0';
//     printf("Server: %s\n", buffer);

//     fd_set read_fds;
//     struct timeval timeout;

//     // Main game loop
//     while (1) {
//         FD_ZERO(&read_fds);
//         FD_SET(sockfd, &read_fds);  // Monitor socket for incoming messages
//         FD_SET(STDIN_FILENO, &read_fds);  // Monitor stdin for user input

//         // Set timeout to null for blocking select()
//         timeout.tv_sec = 0;
//         timeout.tv_usec = 500000;  // Adjust this as needed

//         int activity = select(sockfd + 1, &read_fds, NULL, NULL, &timeout);

//         if (activity < 0) {
//             perror("select error");
//             close(sockfd);
//             exit(EXIT_FAILURE);
//         }

//         // If data is available from the server
//         if (FD_ISSET(sockfd, &read_fds)) {
//             n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL,
//                          (struct sockaddr *)&servaddr, &len);
//             buffer[n] = '\0';

//             // Check for game over
//             if (is_game_over(buffer)) {
//                 printf("\n======================\n");
//                 printf("Game Over!\n");
//                 printf("%s\n", buffer);  // Show who won or if it's a draw
//                 printf("======================\n");
//                 close(sockfd);
//                 return 0;
//             }

//             // Display the board update
//             if (buffer[0] == 'X' || buffer[0] == 'O' || buffer[0] == 'a') {
//                 print_board(buffer);
//                 continue;
//             }

//             // Check if it's the player's turn
//             if (strncmp(buffer, "Your turn", 9) == 0) {
//                 printf("Your turn!\n");
//             } else {
//                 // Show any other server message
//                 printf("Server: %s\n", buffer);
//             }
//         }

//         // If user input is available
//         if (FD_ISSET(STDIN_FILENO, &read_fds)) {
//             getValidInput(message);

//             if (strcmp(message, "exit") == 0) {
//                 printf("Exiting game...\n");
//                 close(sockfd);
//                 return 0;
//             }

//             // Send move to server
//             sendto(sockfd, message, strlen(message),
//                    MSG_CONFIRM, (const struct sockaddr *)&servaddr, sizeof(servaddr));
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
// #include <sys/select.h>

// #define PORT 8080
// #define MAXLINE 1024

// void clearInputBuffer() {
//     int c;
//     while ((c = getchar()) != '\n' && c != EOF);
// }

// int valid(char* input) {
//     if (strlen(input) != 3) return 0;
//     if (isdigit(input[0]) && input[1] == ' ' && isdigit(input[2])) {
//         char a = input[0];
//         char b = input[2];
//         if ((a == '1' || a == '2' || a == '3') && 
//             (b == '1' || b == '2' || b == '3')) {
//             return 1;
//         }
//     }
//     return 0;
// }

// void getValidInput(char* message) {
//     while (1) {
//         printf("Enter your move (format: 'row col', e.g., '1 2'): ");
//         fflush(stdout);
        
//         if (fgets(message, MAXLINE, stdin) != NULL) {
//             message[strcspn(message, "\n")] = 0;
            
//             if (strcmp(message, "exit") == 0) {
//                 return;
//             }
            
//             if (valid(message)) {
//                 return;
//             }
            
//             printf("Invalid input! Please enter two digits (1-3) separated by a space (e.g., '1 2')\n");
//         }
//     }
// }

// int is_game_over(const char* message) {
//     return (strstr(message, "Won!") != NULL || 
//             strstr(message, "draw") != NULL);
// }

// void print_board(char* board) {
//     printf("\nCurrent Board:\n");
//     for (int i = 0; i < 9; i++) {
//         if (i % 3 == 0 && i > 0) {
//             printf("\n");
//         }
//         char symbol = board[i];
//         if (symbol == 'a') symbol = '_';  // Replace 'a' with '_' for empty spaces
//         printf("%c ", symbol);
//     }
//     printf("\n\n");
// }

// int main() {
//     int sockfd;
//     char buffer[MAXLINE];
//     char message[MAXLINE];
//     struct sockaddr_in servaddr;

//     // Create socket
//     if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
//         perror("socket creation failed");
//         exit(EXIT_FAILURE);
//     }

//     memset(&servaddr, 0, sizeof(servaddr));
//     servaddr.sin_family = AF_INET;
//     servaddr.sin_port = htons(PORT);
//     servaddr.sin_addr.s_addr = INADDR_ANY;

//     socklen_t len = sizeof(servaddr);

//     // Send initial connection message
//     printf("Connecting to server...\n");
//     sendto(sockfd, "Client connected", strlen("Client connected"),
//            MSG_CONFIRM, (const struct sockaddr *)&servaddr, sizeof(servaddr));

//     // Receive connection confirmation
//     int n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL,
//                      (struct sockaddr *)&servaddr, &len);
//     buffer[n] = '\0';
//     printf("Server: %s\n", buffer);

//     fd_set read_fds;
//     struct timeval timeout;

//     // Main game loop
//     while (1) {
//         FD_ZERO(&read_fds);
//         FD_SET(sockfd, &read_fds);  // Monitor socket for incoming messages
//         FD_SET(STDIN_FILENO, &read_fds);  // Monitor stdin for user input

//         // Set timeout to null for blocking select()
//         timeout.tv_sec = 0;
//         timeout.tv_usec = 500000;  // Adjust this as needed

//         int activity = select(sockfd + 1, &read_fds, NULL, NULL, &timeout);

//         if (activity < 0) {
//             perror("select error");
//             close(sockfd);
//             exit(EXIT_FAILURE);
//         }

//         // If data is available from the server
//         if (FD_ISSET(sockfd, &read_fds)) {
//             n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL,
//                          (struct sockaddr *)&servaddr, &len);
//             buffer[n] = '\0';

//             // Check for game over
//             if (is_game_over(buffer)) {
//                 printf("\n======================\n");
//                 printf("Game Over!\n");
//                 printf("%s\n", buffer);  // Show who won or if it's a draw
//                 printf("======================\n");
//                 close(sockfd);
//                 return 0;
//             }

//             // Display the board update
//             if (buffer[0] == 'X' || buffer[0] == 'O' || buffer[0] == 'a') {
//                 print_board(buffer);
//                 continue;
//             }

//             // Check if it's the player's turn
//             if (strncmp(buffer, "Your turn", 9) == 0) {
//                 printf("Your turn!\n");
//             } else {
//                 // Show any other server message
//                 printf("Server: %s\n", buffer);
//             }
//         }

//         // If user input is available
//         if (FD_ISSET(STDIN_FILENO, &read_fds)) {
//             getValidInput(message);

//             if (strcmp(message, "exit") == 0) {
//                 printf("Exiting game...\n");
//                 close(sockfd);
//                 return 0;
//             }

//             // Send move to server
//             sendto(sockfd, message, strlen(message),
//                    MSG_CONFIRM, (const struct sockaddr *)&servaddr, sizeof(servaddr));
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
// #include <termios.h>
// #include <fcntl.h>
// #include <ctype.h>

// #define PORT 8080
// #define MAXLINE 1024

// void clearInputBuffer() {
//     int c;
//     while ((c = getchar()) != '\n' && c != EOF);
// }

// int inputAvailable() {
//     struct timeval tv;
//     fd_set fds;
//     tv.tv_sec = 0;
//     tv.tv_usec = 0;
//     FD_ZERO(&fds);
//     FD_SET(STDIN_FILENO, &fds);
//     select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv);
//     return FD_ISSET(STDIN_FILENO, &fds);
// }

// int valid(char* input) {
//     if (strlen(input) != 3) return 0;
//     if (isdigit(input[0]) && input[1] == ' ' && isdigit(input[2])) {
//         char a = input[0];
//         char b = input[2];
//         if ((a == '1' || a == '2' || a == '3') && 
//             (b == '1' || b == '2' || b == '3')) {
//             return 1;
//         }
//     }
//     return 0;
// }

// void getValidInput(char* message) {
//     while (1) {
//         printf("Enter your move (format: 'row col', e.g., '1 2'): ");
//         fflush(stdout);
        
//         if (fgets(message, MAXLINE, stdin) != NULL) {
//             message[strcspn(message, "\n")] = 0;
            
//             if (strcmp(message, "exit") == 0) {
//                 return;
//             }
            
//             if (valid(message)) {
//                 return;
//             }
            
//             printf("Invalid input! Please enter two digits (1-3) separated by a space (e.g., '1 2')\n");
//         }
//     }
// }

// int is_game_over(const char* message) {
//     return (strstr(message, "Won!") != NULL || 
//             strstr(message, "draw") != NULL);
// }

// void print_board(char* board) {
//     printf("\nCurrent Board:\n");
//     for (int i = 0; i < 9; i++) {
//         if (i % 3 == 0 && i > 0) {
//             printf("\n");
//         }
//         char symbol = board[i];
//         if (symbol == 'a') symbol = '_';  // Replace 'a' with '_' for empty spaces
//         printf("%c ", symbol);
//     }
//     printf("\n\n");
// }

// int main() {
//     int sockfd;
//     char buffer[MAXLINE];
//     char message[MAXLINE];
//     struct sockaddr_in servaddr;

//     // Create socket
//     if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
//         perror("socket creation failed");
//         exit(EXIT_FAILURE);
//     }

//     memset(&servaddr, 0, sizeof(servaddr));
//     servaddr.sin_family = AF_INET;
//     servaddr.sin_port = htons(PORT);
//     servaddr.sin_addr.s_addr = INADDR_ANY;

//     socklen_t len = sizeof(servaddr);

//     // Send initial connection message
//     printf("Connecting to server...\n");
//     sendto(sockfd, "Client connected", strlen("Client connected"),
//            MSG_CONFIRM, (const struct sockaddr *)&servaddr, sizeof(servaddr));

//     // Receive connection confirmation
//     int n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL,
//                      (struct sockaddr *)&servaddr, &len);
//     buffer[n] = '\0';
//     printf("Server: %s\n", buffer);

//     // Main game loop
//     while (1) {
//         // Receive message from server
//         n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL,
//                     (struct sockaddr *)&servaddr, &len);
//         buffer[n] = '\0';

//         // Check for game over
//         if (is_game_over(buffer)) {
//             printf("\n======================\n");
//             printf("Game Over!\n");
//             printf("%s\n", buffer);
//             printf("======================\n");
//             close(sockfd);
//             return 0;
//         }

//         // If it's not the player's turn, just show the board or message
//         if (strncmp(buffer, "Your turn", 9) != 0) {
//             // If the message contains board state (starts with 'X', 'O', or 'a')
//             if (buffer[0] == 'X' || buffer[0] == 'O' || buffer[0] == 'a') {
//                 print_board(buffer);
//             } else {
//                 printf("Server: %s\n", buffer);
//             }
//             continue;
//         }

//         // It's the player's turn
//         printf("Your turn!\n");
        
//         // Keep trying until a valid move is accepted
//         while (1) {
//             getValidInput(message);

//             if (strcmp(message, "exit") == 0) {
//                 printf("Exiting game...\n");
//                 close(sockfd);
//                 return 0;
//             }

//             // Send move to server
//             sendto(sockfd, message, strlen(message),
//                    MSG_CONFIRM, (const struct sockaddr *)&servaddr, sizeof(servaddr));

//             // Get server's response
//             n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL,
//                         (struct sockaddr *)&servaddr, &len);
//             buffer[n] = '\0';

//             // If it's a board update, show it
//             if (buffer[0] == 'X' || buffer[0] == 'O' || buffer[0] == 'a') {
//                 print_board(buffer);
//                 continue;
//             }

//             // Check if the move was invalid
//             if (strstr(buffer, "Invalid") != NULL || 
//                 strstr(buffer, "Position already taken") != NULL) {
//                 printf("Server: %s\n", buffer);
//                 continue;
//             }

//             // Move was accepted
//             printf("Server: %s\n", buffer);
//             break;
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
// #include <termios.h>
// #include <fcntl.h>
// #include <ctype.h>

// #define PORT 8080
// #define MAXLINE 1024

// void clearInputBuffer() {
//     int c;
//     while ((c = getchar()) != '\n' && c != EOF);
// }

// int inputAvailable() {
//     struct timeval tv;
//     fd_set fds;
//     tv.tv_sec = 0;
//     tv.tv_usec = 0;
//     FD_ZERO(&fds);
//     FD_SET(STDIN_FILENO, &fds);
//     select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv);
//     return FD_ISSET(STDIN_FILENO, &fds);
// }

// int valid(char* input) {
//     if (strlen(input) != 3) return 0;
//     if (isdigit(input[0]) && input[1] == ' ' && isdigit(input[2])) {
//         char a = input[0];
//         char b = input[2];
//         if ((a == '1' || a == '2' || a == '3') && 
//             (b == '1' || b == '2' || b == '3')) {
//             return 1;
//         }
//     }
//     return 0;
// }

// void getValidInput(char* message) {
//     while (1) {
//         printf("Enter your move (format: 'row col', e.g., '1 2'): ");
//         fflush(stdout);
        
//         if (fgets(message, MAXLINE, stdin) != NULL) {
//             message[strcspn(message, "\n")] = '\0';
            
//             if (strcmp(message, "exit") == 0) {
//                 return;
//             }
            
//             if (valid(message)) {
//                 return;
//             }
            
//             printf("Invalid input! Please enter two digits (1-3) separated by a space (e.g., '1 2')\n");
//             clearInputBuffer();
//         }
//     }
// }

// int check_for_board(char* input) {
//     if(input[0]=='a' || input[0]=='X' || input[0]=='O'){
//         return 1;
//     }
//     return 0;  // Check if the message starts with "BOARD:"
// }

// void print_arr(char* arr) {
//     printf("Score board\n");
//     for (int i = 6; i < 15; i++) {  // Start from index 6 to skip the "BOARD:" prefix
//         if ((i - 6) % 3 == 0 && i > 6) {
//             printf("\n");
//         }
//         printf("%c ", arr[i]);
//     }
//     printf("\n");
//     // if(strlen(arr)>15){
//     //     char dst[100];
//     //     strncpy(dst,arr+15,strlen(arr));
//     //     dst[strlen(arr)-15]='\0';
//     //     printf("%s\n",dst);
//     // }
//     return;
// }


// int main() {
//     int sockfd;
//     char buffer[MAXLINE];
//     char message[MAXLINE];
//     struct sockaddr_in servaddr;

//     if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
//         perror("socket creation failed");
//         exit(EXIT_FAILURE);
//     }

//     memset(&servaddr, 0, sizeof(servaddr));
//     servaddr.sin_family = AF_INET;
//     servaddr.sin_port = htons(PORT);
//     servaddr.sin_addr.s_addr = INADDR_ANY;

//     int n, len;
//     len = sizeof(servaddr);

//     sendto(sockfd, "Client connected", strlen("Client connected"),
//            MSG_CONFIRM, (const struct sockaddr *)&servaddr, sizeof(servaddr));

//     n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL,
//                  (struct sockaddr *)&servaddr, &len);
//     buffer[n] = '\0';
//     printf("Server: %s\n", buffer);

//     while (1) {
//         printf("Waiting for your turn...\n");

//         if (inputAvailable()) {
//             clearInputBuffer();
//             printf("Ignored input while waiting for turn.\n");
//         }

//         n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL,
//                      (struct sockaddr *)&servaddr, &len);
//         buffer[n] = '\0';

//         if (strcmp(buffer, "Your turn") == 0) {
//             if (inputAvailable()) {
//                 clearInputBuffer();
//                 printf("Cleared pending input. Please enter your move now.\n");
//             }

//             while (1) {
//                 memset(message, 0, MAXLINE);
//                 getValidInput(message);

//                 sendto(sockfd, message, strlen(message),
//                        MSG_CONFIRM, (const struct sockaddr *)&servaddr, sizeof(servaddr));

//                 if (strcmp(message, "exit") == 0) {
//                     printf("Exiting...\n");
//                     close(sockfd);
//                     return 0;
//                 }

//                 n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL,
//                             (struct sockaddr *)&servaddr, &len);
//                 buffer[n] = '\0';
//                 int x = check_for_board(buffer);
//                 if(x==1){

//                     print_arr(buffer);
//                 }
//                 else{
//                     printf("Server: %s\n", buffer);

//                 // If position is already taken, try again
//                     if (strstr(buffer, "Position already taken") != NULL) {
//                         continue;
//                     }
                    
//                     // If any other kind of invalid input, try again
//                     if (strstr(buffer, "Invalid") != NULL) {
//                         continue;
//                     }
//                 }
//                 // If we get here, the move was accepted
//                 break;
//             }
//         }
//     }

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
// #include <termios.h>
// #include <fcntl.h>
// #include <ctype.h>  // For isdigit

// #define PORT 8080
// #define MAXLINE 1024

// // Function to clear input buffer
// void clearInputBuffer() {
//     int c;
//     while ((c = getchar()) != '\n' && c != EOF);
// }

// // Function to check if input is available
// int inputAvailable() {
//     struct timeval tv;
//     fd_set fds;
//     tv.tv_sec = 0;
//     tv.tv_usec = 0;
//     FD_ZERO(&fds);
//     FD_SET(STDIN_FILENO, &fds);
//     select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv);
//     return FD_ISSET(STDIN_FILENO, &fds);
// }

// // Function to validate input format
// int valid(char* input) {
//     if (strlen(input) != 3) return 0;
//     if (isdigit(input[0]) && input[1] == ' ' && isdigit(input[2])) {
//         char a = input[0];
//         char b = input[2];
//         if ((a == '1' || a == '2' || a == '3') && 
//             (b == '1' || b == '2' || b == '3')) {
//             return 1;
//         }
//     }
//     return 0;
// }

// // Function to get valid input from user
// void getValidInput(char* message) {
//     while (1) {
//         printf("Enter your move (format: 'row col', e.g., '1 2'): ");
//         fflush(stdout);
        
//         if (fgets(message, MAXLINE, stdin) != NULL) {
//             // Remove trailing newline
//             message[strcspn(message, "\n")] = '\0';
            
//             // Check for exit command
//             if (strcmp(message, "exit") == 0) {
//                 return;
//             }
            
//             // Validate input
//             if (valid(message)) {
//                 return;
//             }
            
//             printf("Invalid input! Please enter two digits (1-3) separated by a space (e.g., '1 2')\n");
//             clearInputBuffer();
//         }
//     }
// }

// int main() {
//     int sockfd;
//     char buffer[MAXLINE];
//     char message[MAXLINE];
//     struct sockaddr_in servaddr;

//     // Creating socket file descriptor
//     if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
//         perror("socket creation failed");
//         exit(EXIT_FAILURE);
//     }

//     memset(&servaddr, 0, sizeof(servaddr));

//     // Filling server information
//     servaddr.sin_family = AF_INET;
//     servaddr.sin_port = htons(PORT);
//     servaddr.sin_addr.s_addr = INADDR_ANY;

//     int n, len;
//     len = sizeof(servaddr);

//     // Send initial message to server
//     sendto(sockfd, (const char *)"Client connected", strlen("Client connected"),
//            MSG_CONFIRM, (const struct sockaddr *)&servaddr, sizeof(servaddr));

//     // Receive initial connection confirmation
//     n = recvfrom(sockfd, (char *)buffer, MAXLINE, MSG_WAITALL,
//                  (struct sockaddr *)&servaddr, &len);
//     buffer[n] = '\0';
//     printf("Server: %s\n", buffer);

//     while (1) {
//         // Wait for "Your turn" from the server
//         printf("Waiting for your turn...\n");

//         // Clear any pending input before waiting
//         if (inputAvailable()) {
//             clearInputBuffer();
//             printf("Ignored input while waiting for turn.\n");
//         }

//         n = recvfrom(sockfd, (char *)buffer, MAXLINE, MSG_WAITALL,
//                      (struct sockaddr *)&servaddr, &len);
//         buffer[n] = '\0';

//         if (strcmp(buffer, "Your turn") == 0) {
//             // Clear any input that might have accumulated while waiting
//             if (inputAvailable()) {
//                 clearInputBuffer();
//                 printf("Cleared pending input. Please enter your move now.\n");
//             }

//             // Get valid input from user
//             memset(message, 0, MAXLINE);
//             getValidInput(message);

//             // Send the message to server
//             sendto(sockfd, (const char *)message, strlen(message),
//                    MSG_CONFIRM, (const struct sockaddr *)&servaddr, sizeof(servaddr));

//             // If client wants to exit
//             if (strcmp(message, "exit") == 0) {
//                 printf("Exiting...\n");
//                 break;
//             }

//             // Wait for server's response
//             do {
//                 n = recvfrom(sockfd, (char *)buffer, MAXLINE, MSG_WAITALL,
//                             (struct sockaddr *)&servaddr, &len);
//                 buffer[n] = '\0';
//                 printf("Server: %s\n", buffer);

//                 // If server requests new input due to invalid move
//                 if (strstr(buffer, "Invalid") != NULL) {
//                     memset(message, 0, MAXLINE);
//                     getValidInput(message);
//                     sendto(sockfd, (const char *)message, strlen(message),
//                            MSG_CONFIRM, (const struct sockaddr *)&servaddr, sizeof(servaddr));
//                 }
//             } while (strstr(buffer, "Invalid") != NULL);
//         }
//     }

//     close(sockfd);
//     return 0;
// }
