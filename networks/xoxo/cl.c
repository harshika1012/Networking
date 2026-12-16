#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/time.h>

#define PORT 8081
#define MAXLINE 1024

// Function to print the game board
void print_board(const char* board_str) {
    printf("\nCurrent Board:\n%s\n", board_str);
}

int main() {
    int sockfd;
    char buffer[MAXLINE];
    char message[MAXLINE];
    struct sockaddr_in servaddr;
    int game_active = 1;
    
    // Creating socket file descriptor
    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("socket creation failed");
        exit(EXIT_FAILURE);
    }

    memset(&servaddr, 0, sizeof(servaddr));

    // Filling server information
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(PORT);
    servaddr.sin_addr.s_addr = INADDR_ANY;

    int n, len;
    len = sizeof(servaddr);

    // Set up timeout for receiving messages
    struct timeval tv;
    tv.tv_sec = 30;  // 30 second timeout
    tv.tv_usec = 0;
    if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) < 0) {
        perror("Error setting timeout");
        exit(EXIT_FAILURE);
    }

    printf("Connecting to TicTacToe server...\n");
    
    // Send initial connection message
    sendto(sockfd, "Client connected", strlen("Client connected"), 
           MSG_CONFIRM, (const struct sockaddr *)&servaddr, sizeof(servaddr));

    // Receive initial connection confirmation
    n = recvfrom(sockfd, (char *)buffer, MAXLINE, MSG_WAITALL, 
                 (struct sockaddr *)&servaddr, &len);
    if (n < 0) {
        perror("Error connecting to server");
        exit(EXIT_FAILURE);
    }
    buffer[n] = '\0';
    printf("Server: %s\n", buffer);

    // Main game loop
    while (game_active) {
        // Receive message from server
        n = recvfrom(sockfd, (char *)buffer, MAXLINE, MSG_WAITALL, 
                     (struct sockaddr *)&servaddr, &len);
        
        if (n < 0) {
            printf("Server timeout or error. Exiting...\n");
            break;
        }

        buffer[n] = '\0';
        
        // Check for game end conditions
        if (strstr(buffer, "Game ended") != NULL) {
            printf("Server: %s\n", buffer);
            break;
        }

        // Handle different message types
        if (strstr(buffer, "Current board:") != NULL) {
            // Display the board
            print_board(buffer + strlen("Current board:\n"));
        } 
        else if (strstr(buffer, "Your turn!") != NULL) {
            // It's this client's turn
            printf("\nServer: %s\n", buffer);
            
            while (1) {
                printf("Enter coordinates (x,y) or 'exit' to quit: ");
                fgets(message, MAXLINE, stdin);
                message[strcspn(message, "\n")] = '\0';  // Remove trailing newline

                if (strlen(message) == 0) continue;  // Skip empty input

                if (strcmp(message, "exit") == 0) {
                    game_active = 0;
                    sendto(sockfd, message, strlen(message), MSG_CONFIRM, 
                           (const struct sockaddr *)&servaddr, sizeof(servaddr));
                    break;
                }

                // Validate input format (x,y)
                if ((strlen(message) == 3) && 
                    (message[0] >= '0' && message[0] <= '2') && 
                    (message[1] == ',') && 
                    (message[2] >= '0' && message[2] <= '2')) {
                    
                    sendto(sockfd, message, strlen(message), MSG_CONFIRM, 
                           (const struct sockaddr *)&servaddr, sizeof(servaddr));
                    break;
                } else {
                    printf("Invalid input! Use format: x,y (e.g., 1,2)\n");
                }
            }
        }
        else if (strstr(buffer, "Play again?") != NULL) {
            printf("\nServer: %s\n", buffer);
            
            while (1) {
                printf("Enter 'yes' or 'no': ");
                fgets(message, MAXLINE, stdin);
                message[strcspn(message, "\n")] = '\0';

                if (strcmp(message, "yes") == 0 || strcmp(message, "no") == 0) {
                    sendto(sockfd, message, strlen(message), MSG_CONFIRM, 
                           (const struct sockaddr *)&servaddr, sizeof(servaddr));
                    if (strcmp(message, "no") == 0) {
                        game_active = 0;
                    }
                    break;
                } else {
                    printf("Invalid input! Please enter 'yes' or 'no'\n");
                }
            }
        }
        else if (strstr(buffer, "wins!") != NULL || 
                 strstr(buffer, "draw!") != NULL) {
            // Game end announcement
            printf("\nServer: %s\n", buffer);
        }
        else {
            // Other server messages
            printf("Server: %s\n", buffer);
        }
    }

    close(sockfd);
    printf("Thanks for playing!\n");
    return 0;
}