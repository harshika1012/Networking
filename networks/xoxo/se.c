#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/time.h>
#include<ctype.h>
#include<time.h>

#define PORT 8081
#define MAXLINE 1024
#define MAX_CLIENTS 2

// Function prototypes
// void clean_the_data(int arr[3][3]);
// int valid(char* buffer);
// int check_place(int x, int y, int arr[3][3], int current_client);
// int game_completion(int arr[3][3]);
// int count_possible_places(int arr[3][3]);
// char* copy_to_str(int arr[3][3], char* res);


int send_full(int socket, char *buffer, size_t length) {
    size_t total_sent = 0;
    while (total_sent < length) {
        ssize_t sent = send(socket, buffer + total_sent, length - total_sent, 0);
        if (sent == -1) {
            perror("send failed");
            return -1;
        }
        total_sent += sent;
    }
    return 0;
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

void print_arr(char arr[][3]){
    for(int i=0;i<3;i++){
        for(int j=0;j<3;j++){
            printf("%c ",arr[i][j]);
        }
        printf("\n");
    }
}

int check_place(int x, int y , char arr[][3], int cli){
    if(arr[x-1][y-1]=='a'){
        if(cli==0){
            arr[x-1][y-1] = 'X';
        }
        else{
            arr[x-1][y-1] = 'O';
        }
        return 1;
    }
    else{
        return 0;
    }
}

int game_completion(char arr[][3]){
    // player 1
    if((arr[0][0]=='X' && arr[0][1]=='X' && arr[0][2]=='X')){
        return 1;
    }
    else if((arr[1][0]=='X' && arr[1][1]=='X' && arr[1][2]=='X')){
        return 1;
    }
    else if((arr[2][0]=='X' && arr[2][1]=='X' && arr[2][2]=='X')){
        return 1;
    }
    else if((arr[0][0]=='X' && arr[1][0]=='X' && arr[2][0]=='X')){
        return 1;
    }
    else if((arr[0][1]=='X' && arr[1][1]=='X' && arr[2][1]=='X')){
        return 1;
    }
    else if((arr[0][2]=='X' && arr[1][2]=='X' && arr[2][2]=='X')){
        return 1;
    }
    else if((arr[0][0]=='X' && arr[1][1]=='X' && arr[2][2]=='X')){
        return 1;
    }
    else if((arr[0][2]=='X' && arr[1][1]=='X' && arr[2][0]=='X')){
        return 1;
    }
    // player 2
    else if((arr[0][0]=='O' && arr[0][1]=='O' && arr[0][2]=='O')){
        return 2;
    }
    else if((arr[1][0]=='O' && arr[1][1]=='O' && arr[1][2]=='O')){
        return 2;
    }
    else if((arr[2][0]=='O' && arr[2][1]=='O' && arr[2][2]=='O')){
        return 2;
    }
    else if((arr[0][0]=='O' && arr[1][0]=='O' && arr[2][0]=='O')){
        return 2;
    }
    else if((arr[0][1]=='O' && arr[1][1]=='O' && arr[2][1]=='O')){
        return 2;
    }
    else if((arr[0][2]=='O' && arr[1][2]=='O' && arr[2][2]=='O')){
        return 2;
    }
    else if((arr[0][0]=='O' && arr[1][1]=='O' && arr[2][2]=='O')){
        return 2;
    }
    else if((arr[0][2]=='O' && arr[1][1]=='O' && arr[2][0]=='O')){
        return 2;
    }
    else{
        return 0;
    }
}

int count_possible_places(char arr[][3]){
    int count=0;
    for(int i=0;i<3;i++){
        for(int j=0;j<3;j++){
            if(arr[i][j]=='a'){
                count++;
            }
        }
    }
    if(count==0){
        return 1; // No places left -> Draw
    }
    return 0;
}

void clean_the_data(char arr[][3]){
    for(int i=0;i<3;i++){
        for(int j=0;j<3;j++){
            arr[i][j]='a';
        }
    }
}

char* copy_to_str(char arr[][3],char* str){
    int k=0;
    for(int i=0;i<3;i++){
        for(int j=0;j<3;j++){
            str[k] = arr[i][j];
            k++;
        }
    }
    return str;
}

// Function to compare two sockaddr_in structs
int compare_sockaddr(struct sockaddr_in *addr1, struct sockaddr_in *addr2) {
    return addr1->sin_addr.s_addr == addr2->sin_addr.s_addr &&
           addr1->sin_port == addr2->sin_port;
}

int main() {
    int sockfd;
    char buffer[MAXLINE];
    struct sockaddr_in servaddr, cliaddr1, cliaddr2, cliaddr;
    int client_count = 0;
    int len, n;
    int client1_active = 1, client2_active = 1;
    char arr[3][3]; // Game board
    clean_the_data(arr);
    int turn = 0;
    int play_again = 1;

    // Creating socket file descriptor
    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("socket creation failed");
        exit(EXIT_FAILURE);
    }

    memset(&servaddr, 0, sizeof(servaddr));
    memset(&cliaddr1, 0, sizeof(cliaddr1));
    memset(&cliaddr2, 0, sizeof(cliaddr2));

    // Filling server information
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = INADDR_ANY;
    servaddr.sin_port = htons(PORT);

    // Bind the socket with the server address
    if (bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr)) < 0) {
        perror("bind failed");
        exit(EXIT_FAILURE);
    }

    len = sizeof(cliaddr);
    printf("UDP TicTacToe Server started on port %d\n", PORT);

    // Wait for two clients to connect
    while (client_count < 2) {
        n = recvfrom(sockfd, (char *)buffer, MAXLINE, MSG_WAITALL, (struct sockaddr *)&cliaddr, &len);
        buffer[n] = '\0';

        if (client_count == 0) {
            // First client connection
            cliaddr1 = cliaddr;
            client_count++;
            printf("Client 1 connected: %s\n", buffer);
            sendto(sockfd, "Connected as Player 1", strlen("Connected as Player 1"), 
                  MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
        } else if (client_count == 1 && !compare_sockaddr(&cliaddr, &cliaddr1)) {
            // Second client connection
            cliaddr2 = cliaddr;
            client_count++;
            printf("Client 2 connected: %s\n", buffer);
            sendto(sockfd, "Connected as Player 2", strlen("Connected as Player 2"), 
                  MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
        }
    }

    // Main game loop
    while (play_again && client1_active && client2_active) {
        clean_the_data(arr);  // Reset the game board
        turn = 0;  // Reset turn to Player 1
        
        // Send game start notification to both players
        char start_msg[] = "Game is starting! Board format is:\n0,0 | 0,1 | 0,2\n1,0 | 1,1 | 1,2\n2,0 | 2,1 | 2,2";
        sendto(sockfd, start_msg, strlen(start_msg), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
        sendto(sockfd, start_msg, strlen(start_msg), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);

        while (1) {
            struct sockaddr_in *current_client = (turn == 0) ? &cliaddr1 : &cliaddr2;
            struct sockaddr_in *other_client = (turn == 0) ? &cliaddr2 : &cliaddr1;

            // Send turn notification
            snprintf(buffer, sizeof(buffer), "Your turn! Enter coordinates (x,y): ");
            sendto(sockfd, buffer, strlen(buffer), MSG_CONFIRM, (struct sockaddr *)current_client, len);

            // Set up select() for timeout
            fd_set readfds;
            struct timeval timeout;
            timeout.tv_sec = 30;  // 30 second timeout
            timeout.tv_usec = 0;

            FD_ZERO(&readfds);
            FD_SET(sockfd, &readfds);

            int activity = select(sockfd + 1, &readfds, NULL, NULL, &timeout);

            if (activity < 0) {
                perror("select error");
                break;
            } else if (activity == 0) {
                // Timeout occurred
                snprintf(buffer, sizeof(buffer), "Player %d timed out!", turn + 1);
                sendto(sockfd, buffer, strlen(buffer), MSG_CONFIRM, (struct sockaddr *)current_client, len);
                sendto(sockfd, buffer, strlen(buffer), MSG_CONFIRM, (struct sockaddr *)other_client, len);
                break;
            }

            if (FD_ISSET(sockfd, &readfds)) {
                struct sockaddr_in recv_addr;
                socklen_t recv_len = sizeof(recv_addr);
                
                n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL, (struct sockaddr *)&recv_addr, &recv_len);
                buffer[n] = '\0';

                // Verify the message is from the current player
                if (!compare_sockaddr(&recv_addr, current_client)) {
                    sendto(sockfd, "Not your turn!", strlen("Not your turn!"), 
                          MSG_CONFIRM, (struct sockaddr *)&recv_addr, recv_len);
                    continue;
                }

                // Handle "exit" command
                if (strcmp(buffer, "exit") == 0) {
                    if (compare_sockaddr(&recv_addr, &cliaddr1)) {
                        client1_active = 0;
                    } else {
                        client2_active = 0;
                    }
                    snprintf(buffer, sizeof(buffer), "Player %d has left the game", turn + 1);
                    sendto(sockfd, buffer, strlen(buffer), MSG_CONFIRM, (struct sockaddr *)other_client, len);
                    break;
                }

                // Process move
                if (valid(buffer)) {
                    int x = buffer[0] - '0';
                    int y = buffer[2] - '0';
                    
                    if (check_place(x, y, arr, turn)) {
                        // Send updated board to both players
                        char board_str[100];
                        char* board_state = copy_to_str(arr, board_str);
                        snprintf(buffer, sizeof(buffer), "Current board:\n%s", board_state);
                        
                        sendto(sockfd, buffer, strlen(buffer), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
                        sendto(sockfd, buffer, strlen(buffer), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);

                        // Check for game completion
                        int finish = game_completion(arr);
                        if (finish != 0) {
                            snprintf(buffer, sizeof(buffer), "Player %d wins!", finish);
                            sendto(sockfd, buffer, strlen(buffer), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
                            sendto(sockfd, buffer, strlen(buffer), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
                            break;
                        }

                        // Check for draw
                        if (count_possible_places(arr) == 0) {
                            snprintf(buffer, sizeof(buffer), "Game is a draw!");
                            sendto(sockfd, buffer, strlen(buffer), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
                            sendto(sockfd, buffer, strlen(buffer), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
                            break;
                        }

                        // Switch turns
                        turn = (turn + 1) % 2;
                    } else {
                        sendto(sockfd, "That position is already taken!", 
                              strlen("That position is already taken!"), 
                              MSG_CONFIRM, (struct sockaddr *)current_client, len);
                    }
                } else {
                    sendto(sockfd, "Invalid input! Use format: x,y (e.g., 1,2)", 
                          strlen("Invalid input! Use format: x,y (e.g., 1,2)"), 
                          MSG_CONFIRM, (struct sockaddr *)current_client, len);
                }
            }
        }

        // Ask about playing again
        if (client1_active && client2_active) {
            char play_again_msg[] = "Play again? (yes/no): ";
            sendto(sockfd, play_again_msg, strlen(play_again_msg), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
            sendto(sockfd, play_again_msg, strlen(play_again_msg), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);

            int yes_responses = 0;
            time_t start_time = time(NULL);
            
            while (yes_responses < 2 && (time(NULL) - start_time) < 30) {
                struct timeval timeout;
                timeout.tv_sec = 1;
                timeout.tv_usec = 0;

                fd_set readfds;
                FD_ZERO(&readfds);
                FD_SET(sockfd, &readfds);

                if (select(sockfd + 1, &readfds, NULL, NULL, &timeout) > 0) {
                    struct sockaddr_in recv_addr;
                    socklen_t recv_len = sizeof(recv_addr);
                    
                    n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL, (struct sockaddr *)&recv_addr, &recv_len);
                    buffer[n] = '\0';
                    
                    if (strncasecmp(buffer, "yes", 3) == 0) {
                        yes_responses++;
                    } else {
                        play_again = 0;
                        break;
                    }
                }
            }

            if (yes_responses < 2) {
                play_again = 0;
            }
        } else {
            play_again = 0;
        }
    }

    // Send final goodbye message
    char goodbye_msg[] = "Game ended. Thank you for playing!";
    if (client1_active) sendto(sockfd, goodbye_msg, strlen(goodbye_msg), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
    if (client2_active) sendto(sockfd, goodbye_msg, strlen(goodbye_msg), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);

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
// #include <sys/select.h>

// #define PORT 8081
// #define MAXLINE 1024

// int compare_sockaddr(struct sockaddr_in *addr1, struct sockaddr_in *addr2) {
//     return addr1->sin_addr.s_addr == addr2->sin_addr.s_addr &&
//            addr1->sin_port == addr2->sin_port;
// }

// int main() {
//     int sockfd;
//     char buffer[MAXLINE];
//     struct sockaddr_in servaddr, cliaddr1, cliaddr2, cliaddr;
//     int client_count = 0;
//     int len, n;
//     int client1_active = 1, client2_active = 1;
//     int current_turn = 1;  // Start with client 1's turn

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
//     printf("Server started on port %d...\n", PORT);

//     // Wait for two clients to connect
//     while (client_count < 2) {
//         memset(buffer, 0, MAXLINE);
//         n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL, (struct sockaddr *)&cliaddr, &len);
//         if (n < 0) continue;
        
//         buffer[n] = '\0';

//         if (client_count == 0) {
//             cliaddr1 = cliaddr;
//             client_count++;
//             sendto(sockfd, "You are Player 1. Waiting for Player 2...", 
//                    strlen("You are Player 1. Waiting for Player 2..."), 
//                    MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//             printf("Client 1 connected\n");
//         } else if (client_count == 1 && !compare_sockaddr(&cliaddr, &cliaddr1)) {
//             cliaddr2 = cliaddr;
//             client_count++;
            
//             // Notify both clients that game is starting
//             sendto(sockfd, "You are Player 2. Game is starting! Wait for your turn.", 
//                    strlen("You are Player 2. Game is starting! Wait for your turn."), 
//                    MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
            
//             sendto(sockfd, "Player 2 has joined. It's your turn!", 
//                    strlen("Player 2 has joined. It's your turn!"), 
//                    MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
            
//             printf("Client 2 connected\n");
//         }
//     }

//     printf("Both clients connected. Starting turn-based communication.\n");

//     // Main game loop
//     while (client1_active && client2_active) {
//         memset(buffer, 0, MAXLINE);
//         n = recvfrom(sockfd, buffer, MAXLINE, MSG_WAITALL, (struct sockaddr *)&cliaddr, &len);
//         if (n < 0) continue;

//         buffer[n] = '\0';

//         // Handle messages based on current turn
//         if (current_turn == 1 && compare_sockaddr(&cliaddr, &cliaddr1)) {
//             // It's client 1's turn and message is from client 1
//             printf("Client 1: %s\n", buffer);
            
//             if (strcmp(buffer, "exit") == 0) {
//                 client1_active = 0;
//                 sendto(sockfd, "Other player has left the game", 
//                        strlen("Other player has left the game"), 
//                        MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
//                 break;
//             }

//             // Forward message to client 2
//             char forward_msg[MAXLINE];
//             snprintf(forward_msg, MAXLINE, "Player 1: %.1013s", buffer);
//             sendto(sockfd, forward_msg, strlen(forward_msg), 
//                    MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);

//             // Change turn to client 2
//             current_turn = 2;
//             sendto(sockfd, "Your turn!", strlen("Your turn!"), 
//                    MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
            
//             sendto(sockfd, "Wait for your turn.", strlen("Wait for your turn."), 
//                    MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);

//         } else if (current_turn == 2 && compare_sockaddr(&cliaddr, &cliaddr2)) {
//             // It's client 2's turn and message is from client 2
//             printf("Client 2: %s\n", buffer);
            
//             if (strcmp(buffer, "exit") == 0) {
//                 client2_active = 0;
//                 sendto(sockfd, "Other player has left the game", 
//                        strlen("Other player has left the game"), 
//                        MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//                 break;
//             }

//             // Forward message to client 1
//             char forward_msg[MAXLINE];
//             snprintf(forward_msg, MAXLINE, "Player 2: %.1013s", buffer);
//             sendto(sockfd, forward_msg, strlen(forward_msg), 
//                    MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);

//             // Change turn to client 1
//             current_turn = 1;
//             sendto(sockfd, "Your turn!", strlen("Your turn!"), 
//                    MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
            
//             sendto(sockfd, "Wait for your turn.", strlen("Wait for your turn."), 
//                    MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
//         } else {
//             // Wrong player tried to send a message
//             sendto(sockfd, "Not your turn!", strlen("Not your turn!"), 
//                    MSG_CONFIRM, (struct sockaddr *)&cliaddr, len);
//         }
//     }

//     close(sockfd);
//     printf("Game ended.\n");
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
// #include <sys/select.h>

// #define PORT 8081
// #define MAXLINE 1024

// // Function to compare two sockaddr_in structs
// int compare_sockaddr(struct sockaddr_in *addr1, struct sockaddr_in *addr2) {
//     return addr1->sin_addr.s_addr == addr2->sin_addr.s_addr &&
//            addr1->sin_port == addr2->sin_port;
// }

// int main() {
//     int sockfd;
//     char buffer[MAXLINE];
//     char *response = "Message received by server";
//     struct sockaddr_in servaddr, cliaddr1, cliaddr2, cliaddr;
//     int client_count = 0;
//     char arr[3][3];
//     // clean_the_data(arr);
//     // int client_socket[2];
   
//     int len, n;
//     int client1_active = 1, client2_active = 1;
//     int turn = 1; // 1 means it's Client 1's turn, 2 means Client 2's turn
//     fd_set readfds;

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

//     // Now we have two clients connected, start alternating communication
//     while (client1_active || client2_active) {
//         FD_ZERO(&readfds);    // Clear the set
//         FD_SET(sockfd, &readfds); // Add socket to the set

//         // Blocking select call, no timeout
//         int activity = select(sockfd + 1, &readfds, NULL, NULL, NULL); // Blocking until activity

//         if (activity < 0) {
//             perror("select error");
//             continue;
//         }

//         // If there's activity on the socket
//         if (FD_ISSET(sockfd, &readfds)) {
//             // Receive message, but only process if it's the current client's turn
//             n = recvfrom(sockfd, (char *)buffer, MAXLINE, MSG_WAITALL, (struct sockaddr *)&cliaddr, &len);
//             buffer[n] = '\0';

//             if (turn == 1 && client1_active && compare_sockaddr(&cliaddr, &cliaddr1)) {
//                 // It's Client 1's turn and message came from Client 1
//                 if (strcmp(buffer, "exit") == 0) {
//                     client1_active = 0;
//                     printf("Client 1 has exited.\n");
//                 } else {
//                     printf("Client 1: %s\n", buffer);
//                     sendto(sockfd, (const char *)response, strlen(response), MSG_CONFIRM, (struct sockaddr *)&cliaddr1, len);
//                 }
//                 turn = 2; // Switch to Client 2's turn
//             } else if (turn == 2 && client2_active && compare_sockaddr(&cliaddr, &cliaddr2)) {
//                 // It's Client 2's turn and message came from Client 2
//                 if (strcmp(buffer, "exit") == 0) {
//                     client2_active = 0;
//                     printf("Client 2 has exited.\n");
//                 } else {
//                     printf("Client 2: %s\n", buffer);
//                     sendto(sockfd, (const char *)response, strlen(response), MSG_CONFIRM, (struct sockaddr *)&cliaddr2, len);
//                 }
//                 turn = 1; // Switch to Client 1's turn
//             } else {
//                 // Ignore the message if it's not the correct client's turn
//                 printf("Message received out of turn. Ignoring.\n");
//             }
//         }
//     }

//     printf("Both clients have exited. Server shutting down.\n");
//     close(sockfd);
//     return 0;
// }







// // // Server side implementation of UDP client-server model
// // #include <stdio.h>
// // #include <stdlib.h>
// // #include <unistd.h>
// // #include <string.h>
// // #include <sys/types.h>
// // #include <sys/socket.h>
// // #include <arpa/inet.h>
// // #include <netinet/in.h>
	
// // #define PORT	 8080
// // #define MAXLINE 1024
	
// // // Driver code
// // int main() {
// // 	int sockfd;
// // 	char buffer[MAXLINE];
// // 	char *hello = "Hello from server";
// // 	struct sockaddr_in servaddr, cliaddr;
		
// // 	// Creating socket file descriptor
// // 	if ( (sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0 ) {
// // 		perror("socket creation failed");
// // 		exit(EXIT_FAILURE);
// // 	}
		
// // 	memset(&servaddr, 0, sizeof(servaddr));
// // 	memset(&cliaddr, 0, sizeof(cliaddr));
		
// // 	// Filling server information
// // 	servaddr.sin_family = AF_INET; // IPv4
// // 	servaddr.sin_addr.s_addr = INADDR_ANY;
// // 	servaddr.sin_port = htons(PORT);
		
// // 	// Bind the socket with the server address
// // 	if ( bind(sockfd, (const struct sockaddr *)&servaddr,
// // 			sizeof(servaddr)) < 0 )
// // 	{
// // 		perror("bind failed");
// // 		exit(EXIT_FAILURE);
// // 	}
		
// // 	int len, n;
	
// // 	len = sizeof(cliaddr); //len is value/result
	
// // 	n = recvfrom(sockfd, (char *)buffer, MAXLINE,
// // 				MSG_WAITALL, ( struct sockaddr *) &cliaddr,
// // 				&len);
// // 	buffer[n] = '\0';
// // 	printf("Client : %s\n", buffer);
// // 	sendto(sockfd, (const char *)hello, strlen(hello),
// // 		MSG_CONFIRM, (const struct sockaddr *) &cliaddr,
// // 			len);
// // 	printf("Hello message sent.\n");
		
// // 	return 0;
// // }
