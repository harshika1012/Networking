#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <ctype.h>

#define PORT 8080
#define MAX_CLIENTS 2
#define BUFFER_SIZE 1024

// Function to send the full buffer to the client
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

int main() {
    int server_fd, client_socket[MAX_CLIENTS];
    struct sockaddr_in address;
    int addrlen = sizeof(address);
    char buffer[BUFFER_SIZE];
    int turn = 0;
    char arr[3][3];
    
    clean_the_data(arr); // Initialize the board to 'a'

    // Initialize client sockets
    for (int i = 0; i < MAX_CLIENTS; i++) {
        client_socket[i] = 0;
    }

    // Create server socket
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    // Bind the server socket
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("Bind failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    // Listen for incoming connections
    if (listen(server_fd, 3) < 0) {
        perror("Listen failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    printf("Waiting for client connections...\n");

    // Accept two clients
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if ((client_socket[i] = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen)) < 0) {
            perror("Accept failed");
            close(server_fd);
            exit(EXIT_FAILURE);
        }
        printf("Client %d connected.\n", i + 1);
    }

    int play_again = 1;

    while (play_again) {
         
        while (1) {
            int current_client = turn; // Keep track of which client’s turn it is

            snprintf(buffer, sizeof(buffer), "Your turn! Please enter a valid input (type 'exit' to disconnect): ");
            send(client_socket[current_client], buffer, strlen(buffer), 0);

            if (count_possible_places(arr)) {
                printf("-----DRAW-----\n");
                snprintf(buffer, sizeof(buffer), "-----DRAW-----\n");
                send(client_socket[0], buffer, strlen(buffer), 0);
                send(client_socket[1], buffer, strlen(buffer), 0);
                break;
            }

            while (1) { // Loop until valid input is received from the current player
                fd_set readfds;
                FD_ZERO(&readfds);
                FD_SET(client_socket[current_client], &readfds);  // Monitor the current client's input
                FD_SET(client_socket[(current_client + 1) % MAX_CLIENTS], &readfds);  // Also monitor the other client to discard their input

                struct timeval timeout;
                timeout.tv_sec = 0;
                timeout.tv_usec = 100000;

                int activity = select(FD_SETSIZE, &readfds, NULL, NULL, &timeout);

                if (activity < 0) {
                    perror("select() error");
                    break;
                }

                if (FD_ISSET(client_socket[current_client], &readfds)) {  // Handle input from current player
                    memset(buffer, 0, sizeof(buffer));
                    int valread = read(client_socket[current_client], buffer, BUFFER_SIZE - 1);

                    if (valread <= 0) {
                        printf("Client %d disconnected.\n", current_client + 1);
                        close(client_socket[current_client]);
                        client_socket[current_client] = 0;
                        play_again = 0;
                        break;
                    }

                    buffer[valread] = '\0';
                    printf("Received from Client %d: %s\n", current_client + 1, buffer);

                    if (strcmp(buffer, "exit") == 0) {
                        printf("Client %d has exited.\n", current_client + 1);
                        close(client_socket[current_client]);
                        client_socket[current_client] = 0;
                        play_again = 0;
                        break;
                    }

                    // Validate and process the input
                    if (valid(buffer)) {
                        int x = (int)buffer[0] - 48;
                        int y = (int)buffer[2] - 48;
                        if (check_place(x, y, arr, current_client)) {
                            print_arr(arr);
                            // char *response1 = "Updated board!\n";
                            char res[100];
                            char* response11 = copy_to_str(arr, res);
                            char board_message[BUFFER_SIZE];
                            snprintf(board_message, sizeof(board_message), "BOARD:%s", response11);  // Add the prefix "BOARD:"
                            send(client_socket[0], board_message, strlen(board_message), 0);
                            send(client_socket[1], board_message, strlen(board_message), 0);

                            // char res[100];
                            // char* response11 = copy_to_str(arr,res);
                            // // printf("%s\n",response11);
                            // send(client_socket[0], response11, strlen(response11), 0);
                            // send(client_socket[1], response11, strlen(response11), 0);
                            break; // Valid move was made, exit the inner loop
                        } else {
                            char *response2 = "Already filled!\n";
                            send(client_socket[current_client], response2, strlen(response2), 0);
                        }
                    } else {
                        snprintf(buffer, sizeof(buffer), "Invalid input. Please enter a valid input: ");
                        send(client_socket[current_client], buffer, strlen(buffer), 0);
                    }
                }

                // If input is received from the other client, discard it
                if (FD_ISSET(client_socket[(current_client + 1) % MAX_CLIENTS], &readfds)) {
                    memset(buffer, 0, sizeof(buffer));
                    int valread = read(client_socket[(current_client + 1) % MAX_CLIENTS], buffer, BUFFER_SIZE - 1);
                    if (valread > 0) {
                        buffer[valread] = '\0';
                        printf("Ignoring message from Client %d (not their turn): %s\n", (current_client + 2), buffer);
                    }
                }
            }

            // Check for game completion after a valid move
            int finish = game_completion(arr);
            if (finish != 0) {
                if (finish == 1) {
                    printf("-----Player 1 Won!!-----\n");
                    snprintf(buffer, sizeof(buffer), "-----Player 1 Won!!-----\n");
                } else if (finish == 2) {
                    printf("-----Player 2 Won!!-----\n");
                    snprintf(buffer, sizeof(buffer), "-----Player 2 Won!!-----\n");
                }
                send(client_socket[0], buffer, strlen(buffer), 0);
                send(client_socket[1], buffer, strlen(buffer), 0);
                break;
            }

            // Switch to the other client's turn
            turn = (turn + 1) % MAX_CLIENTS;
        }

        snprintf(buffer, sizeof(buffer), "Do you want to play again? (Yes/No): ");
        send_full(client_socket[0], buffer, strlen(buffer));
        send_full(client_socket[1], buffer, strlen(buffer));

        char response1[BUFFER_SIZE], response2[BUFFER_SIZE];
        memset(response1, 0, sizeof(response1));
        memset(response2, 0, sizeof(response2));

        int valread1 = read(client_socket[0], response1, BUFFER_SIZE - 1);
        int valread2 = read(client_socket[1], response2, BUFFER_SIZE - 1);

        response1[valread1] = '\0';
        response2[valread2] = '\0';

        if ((strcmp(response1, "Yes") == 0 || strcmp(response1, "yes") == 0) &&
            (strcmp(response2, "Yes") == 0 || strcmp(response2, "yes") == 0)) {
            clean_the_data(arr);
            turn = 0;
            printf("Restarting the game!\n");
        } else {
            play_again = 0;
            printf("Game over! One or both players do not want to play again.\n");
        }
    }

    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (client_socket[i] != 0) {
            close(client_socket[i]);
        }
    }

    close(server_fd);
    return 0;
}





// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include <unistd.h>
// #include <arpa/inet.h>
// #include <ctype.h> // Include this for isdigit

// #define PORT 8081
// #define MAX_CLIENTS 2
// #define BUFFER_SIZE 1024

// // Function to validate the input format
// int valid(char* input) {
//     // Check if the input consists of two digits separated by a space
//     if (isdigit(input[0]) && input[1] == ' ' && isdigit(input[2])) {
//         char a = input[0];
//         char b = input[2];
//         if( (a == '1' || a == '2' || a == '3') &&  (b == '1' || b == '2' || b == '3') ){
//             return 1;
//         }
//         return 0;
//     }
//     return 0; // Invalid input
// }

// void print_arr(char arr[][3]){
//     for(int i=0;i<3;i++){
//         for(int j=0;j<3;j++){
//             printf("%c ",arr[i][j]);
//         }
//         printf("\n");
//     }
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

// int game_completion(char arr[][3]){
//     // player 1
//     if((arr[0][0]=='X' && arr[0][1]=='X' && arr[0][2]=='X')){
//         return 1;
//     }
//     else if((arr[1][0]=='X' && arr[1][1]=='X' && arr[1][2]=='X')){
//         return 1;
//     }
//     else if((arr[2][0]=='X' && arr[2][1]=='X' && arr[2][2]=='X')){
//         return 1;
//     }
//     else if((arr[0][0]=='X' && arr[1][0]=='X' && arr[2][0]=='X')){
//         return 1;
//     }
//     else if((arr[0][1]=='X' && arr[1][1]=='X' && arr[2][1]=='X')){
//         return 1;
//     }
//     else if((arr[0][2]=='X' && arr[1][2]=='X' && arr[2][2]=='X')){
//         return 1;
//     }
//     else if((arr[0][0]=='X' && arr[1][1]=='X' && arr[2][2]=='X')){
//         return 1;
//     }
//     else if((arr[0][2]=='X' && arr[1][1]=='X' && arr[2][0]=='X')){
//         return 1;
//     }
//     // player 2
//     else if((arr[0][0]=='O' && arr[0][1]=='O' && arr[0][2]=='O')){
//         return 2;
//     }
//     else if((arr[1][0]=='O' && arr[1][1]=='O' && arr[1][2]=='O')){
//         return 2;
//     }
//     else if((arr[2][0]=='O' && arr[2][1]=='O' && arr[2][2]=='O')){
//         return 2;
//     }
//     else if((arr[0][0]=='O' && arr[1][0]=='O' && arr[2][0]=='O')){
//         return 2;
//     }
//     else if((arr[0][1]=='O' && arr[1][1]=='O' && arr[2][1]=='O')){
//         return 2;
//     }
//     else if((arr[0][2]=='O' && arr[1][2]=='O' && arr[2][2]=='O')){
//         return 2;
//     }
//     else if((arr[0][0]=='O' && arr[1][1]=='O' && arr[2][2]=='O')){
//         return 2;
//     }
//     else if((arr[0][2]=='O' && arr[1][1]=='O' && arr[2][0]=='O')){
//         return 2;
//     }
//     else{
//         return 0;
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
//     if(count==0){
//         return 1; // No places left -> Draw
//     }
//     return 0;
// }

// void clean_the_data(char arr[][3]){
//     for(int i=0;i<3;i++){
//         for(int j=0;j<3;j++){
//             arr[i][j]='a';
//         }
//     }
// }

// int main() {
//     int server_fd, client_socket[MAX_CLIENTS];
//     struct sockaddr_in address;
//     int addrlen = sizeof(address);
//     char buffer[BUFFER_SIZE];
//     int turn = 0;
//     char arr[3][3];
    
//     clean_the_data(arr); // Initialize the board to 'a'

//     // Initialize client sockets
//     for (int i = 0; i < MAX_CLIENTS; i++) {
//         client_socket[i] = 0;
//     }

//     // Create server socket
//     if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
//         perror("Socket creation failed");
//         exit(EXIT_FAILURE);
//     }

//     address.sin_family = AF_INET;
//     address.sin_addr.s_addr = INADDR_ANY;
//     address.sin_port = htons(PORT);

//     // Bind the server socket
//     if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
//         perror("Bind failed");
//         close(server_fd);
//         exit(EXIT_FAILURE);
//     }

//     // Listen for incoming connections
//     if (listen(server_fd, 3) < 0) {
//         perror("Listen failed");
//         close(server_fd);
//         exit(EXIT_FAILURE);
//     }

//     printf("Waiting for client connections...\n");

//     // Accept two clients
//     for (int i = 0; i < MAX_CLIENTS; i++) {
//         if ((client_socket[i] = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen)) < 0) {
//             perror("Accept failed");
//             close(server_fd);
//             exit(EXIT_FAILURE);
//         }
//         printf("Client %d connected.\n", i + 1);
//     }

//     int play_again = 1; // Variable to track if the game should restart

//     while (play_again) {
//         while (1) {
//             int current_client = turn;

//             // Ask for input
//             snprintf(buffer, sizeof(buffer), "Your turn! Please enter a valid input (type 'exit' to disconnect): ");
//             send(client_socket[current_client], buffer, strlen(buffer), 0);
            
//             if(count_possible_places(arr)){
//                 printf("-----DRAW-----\n");
//                 snprintf(buffer, sizeof(buffer), "-----DRAW-----\n");
//                 send(client_socket[0], buffer, strlen(buffer), 0);
//                 send(client_socket[1], buffer, strlen(buffer), 0);
//                 break;
//             }

//             while (1) { // Loop until valid input is received from the current player
//                 memset(buffer, 0, sizeof(buffer));
//                 int valread = read(client_socket[current_client], buffer, BUFFER_SIZE - 1);

//                 if (valread <= 0) {
//                     printf("Client %d disconnected.\n", current_client + 1);
//                     close(client_socket[current_client]);
//                     client_socket[current_client] = 0;
//                     play_again = 0;
//                     break;
//                 }

//                 buffer[valread] = '\0';  
//                 printf("Received from Client %d: %s\n", current_client + 1, buffer);

//                 // Check for exit command
//                 if (strcmp(buffer, "exit") == 0) {
//                     printf("Client %d has exited.\n", current_client + 1);
//                     close(client_socket[current_client]);
//                     client_socket[current_client] = 0;
//                     play_again = 0;
//                     break;
//                 }

//                 // Ensure input is processed only for the current player's turn
//                 if (current_client == turn) {
//                     // Check if the input is valid
//                     if (valid(buffer)) {
//                         int x = (int)buffer[0] - 48;
//                         int y = (int)buffer[2] - 48;
//                         if(check_place(x, y, arr, current_client)){
//                             print_arr(arr);
//                             char *response1 = "Updated board!\n";
//                             send(client_socket[0], response1, strlen(response1), 0);
//                             send(client_socket[1], response1, strlen(response1), 0);
//                             break;
//                         } else {
//                             char *response2 = "Already filled!\n";
//                             send(client_socket[current_client], response2, strlen(response2), 0);
//                         }
//                     } else {
//                         snprintf(buffer, sizeof(buffer), "Invalid input. Please enter a valid input: ");
//                         send(client_socket[current_client], buffer, strlen(buffer), 0);
//                     }
//                 } else {
//                     // Ignore input if it's not the player's turn
//                     printf("Received input from the wrong player (Client %d). Ignoring...\n", current_client + 1);
//                 }
//             }

//             int finish = game_completion(arr);
//             if(finish != 0) {
//                 if(finish == 1) {
//                     printf("-----Player 1 Won!!-----\n");
//                     snprintf(buffer, sizeof(buffer), "-----Player 1 Won!!-----\n");
//                 } else if(finish == 2) {
//                     printf("-----Player 2 Won!!-----\n");
//                     snprintf(buffer, sizeof(buffer), "-----Player 2 Won!!-----\n");
//                 }
//                 send(client_socket[0], buffer, strlen(buffer), 0);
//                 send(client_socket[1], buffer, strlen(buffer), 0);
//                 break;
//             }

//             // Switch to the other client's turn only if the move was valid
//             turn = (turn + 1) % MAX_CLIENTS;
//               memset(buffer, 0, sizeof(buffer));
//             fd_set readfds;
//             FD_ZERO(&readfds);
//             FD_SET(client_socket[turn], &readfds);

//             struct timeval timeout;
//             timeout.tv_sec = 0;
//             timeout.tv_usec = 100000; 

//             int activity = select(client_socket[turn] + 1, &readfds, NULL, NULL, &timeout);

//             if (activity > 0 && FD_ISSET(client_socket[turn], &readfds)) {
//                 int read_other = read(client_socket[turn], buffer, BUFFER_SIZE - 1);
//                 if (read_other > 0) {
//                     buffer[read_other] = '\0';  // Null-terminate the buffer
//                     printf("Ignoring message from Client %d (not their turn): %s\n", turn + 1, buffer);
//                 }
//             }
//         }

//         // After game ends, ask both players if they want to play again
//         snprintf(buffer, sizeof(buffer), "Do you want to play again? (Yes/No): ");
//         send(client_socket[0], buffer, strlen(buffer), 0);
//         send(client_socket[1], buffer, strlen(buffer), 0);

//         // Receive responses
//         char response1[BUFFER_SIZE], response2[BUFFER_SIZE];
//         memset(response1, 0, sizeof(response1));
//         memset(response2, 0, sizeof(response2));

//         int valread1 = read(client_socket[0], response1, BUFFER_SIZE - 1);
//         int valread2 = read(client_socket[1], response2, BUFFER_SIZE - 1);

//         response1[valread1] = '\0';
//         response2[valread2] = '\0';

//         if ((strcmp(response1, "Yes") == 0 || strcmp(response1, "yes") == 0) &&
//             (strcmp(response2, "Yes") == 0 || strcmp(response2, "yes") == 0)) {
//             // Both players want to play again, reset the game board
//             clean_the_data(arr);
//             turn = 0; // Reset the turn
//             printf("Restarting the game!\n");
//         } else {
//             play_again = 0;
//             printf("Game over! One or both players do not want to play again.\n");
//         }
//     }

//     // Close remaining client sockets
//     for (int i = 0; i < MAX_CLIENTS; i++) {
//         if (client_socket[i] != 0) {
//             close(client_socket[i]);
//         }
//     }

//     // Close the server socket
//     close(server_fd);
//     return 0;
// }






// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include <unistd.h>
// #include <arpa/inet.h>
// #include <ctype.h> // Include this for isdigit

// #define PORT 8081
// #define MAX_CLIENTS 2
// #define BUFFER_SIZE 1024

// // Function to validate the input format
// int valid(char* input) {
//     // Check if the input consists of two digits separated by a space
//     if (isdigit(input[0]) && input[1] == ' ' && isdigit(input[2])) {
//         char a = input[0];
//         char b = input[2];
//         if( (a == '1' || a == '2' || a == '3') &&  (b == '1' || b == '2' || b == '3') ){
//             return 1;
//         }
//         return 0;
//     }
//     return 0; // Invalid input
// }
// void print_arr(char arr[][3]){
//     for(int i=0;i<3;i++){
//         for(int j=0;j<3;j++){
//             printf("%c ",arr[i][j]);
//         }
//         printf("\n");
//     }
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

// int game_completion(char arr[][3]){
//     // player 1
//     if((arr[0][0]=='X' && arr[0][1]=='X' && arr[0][2]=='X')){
//         return 1;
//     }
//     else if((arr[1][0]=='X' && arr[1][1]=='X' && arr[1][2]=='X')){
//         return 1;
//     }
//     else if((arr[2][0]=='X' && arr[2][1]=='X' && arr[2][2]=='X')){
//         return 1;
//     }
//     else if((arr[0][0]=='X' && arr[1][0]=='X' && arr[2][0]=='X')){
//         return 1;
//     }
//     else if((arr[0][1]=='X' && arr[1][1]=='X' && arr[2][1]=='X')){
//         return 1;
//     }
//     else if((arr[0][2]=='X' && arr[1][2]=='X' && arr[2][2]=='X')){
//         return 1;
//     }
//     else if((arr[0][0]=='X' && arr[1][1]=='X' && arr[2][2]=='X')){
//         return 1;
//     }
//     else if((arr[0][2]=='X' && arr[1][1]=='X' && arr[2][0]=='X')){
//         return 1;
//     }
//     // player 2
//     else if((arr[0][0]=='O' && arr[0][1]=='O' && arr[0][2]=='O')){
//         return 2;
//     }
//     else if((arr[1][0]=='O' && arr[1][1]=='O' && arr[1][2]=='O')){
//         return 2;
//     }
//     else if((arr[2][0]=='O' && arr[2][1]=='O' && arr[2][2]=='O')){
//         return 2;
//     }
//     else if((arr[0][0]=='O' && arr[1][0]=='O' && arr[2][0]=='O')){
//         return 2;
//     }
//     else if((arr[0][1]=='O' && arr[1][1]=='O' && arr[2][1]=='O')){
//         return 2;
//     }
//     else if((arr[0][2]=='O' && arr[1][2]=='O' && arr[2][2]=='O')){
//         return 2;
//     }
//     else if((arr[0][0]=='O' && arr[1][1]=='O' && arr[2][2]=='O')){
//         return 2;
//     }
//     else if((arr[0][2]=='O' && arr[1][1]=='O' && arr[2][0]=='O')){
//         return 2;
//     }
//     else{
//         return 0;
//     }
// }

// int count_possible_places(char arr[][3]){
//     int count=0;
//     for(int i=0;i<3;i++){
//         for(int j=0;j<3;j++){
//             if(arr[i][j]=='a'){
//                 count++;
//             }
//             // if(count>1){
//             //     return 0;
//             // }
//         }
//     }
//     if(count==1){
//         return 1;
//     }
//     return 0;
    
// }
// void clean_the_data(char arr[][3]){
//     for(int i=0;i<3;i++){
//         for(int j=0;j<3;j++){
//             arr[i][j]='a';
//         }
//     }
//     return;
// }
// int main() {
//     int server_fd, client_socket[MAX_CLIENTS];
//     struct sockaddr_in address;
//     int addrlen = sizeof(address);
//     char buffer[BUFFER_SIZE];
//     char buffer1[BUFFER_SIZE];
//     char buffer2[BUFFER_SIZE];
//     int turn = 0;
//     char arr[3][3];
//     for(int i=0;i<3;i++){
//         for(int j=0;j<3;j++){
//             arr[i][j] = 'a';
//         }
//     }
//     // print_arr(arr);
//     // Initialize client sockets
//     for (int i = 0; i < MAX_CLIENTS; i++) {
//         client_socket[i] = 0;
//     }

//     // Create server socket
//     if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
//         perror("Socket creation failed");
//         exit(EXIT_FAILURE);
//     }

//     address.sin_family = AF_INET;
//     address.sin_addr.s_addr = INADDR_ANY;
//     address.sin_port = htons(PORT);

//     // Bind the server socket
//     if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
//         perror("Bind failed");
//         close(server_fd);
//         exit(EXIT_FAILURE);
//     }

//     // Listen for incoming connections
//     if (listen(server_fd, 3) < 0) {
//         perror("Listen failed");
//         close(server_fd);
//         exit(EXIT_FAILURE);
//     }

//     printf("Waiting for client connections...\n");

//     // Accept two clients
//     for (int i = 0; i < MAX_CLIENTS; i++) {
//         if ((client_socket[i] = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen)) < 0) {
//             perror("Accept failed");
//             close(server_fd);
//             exit(EXIT_FAILURE);
//         }
//         printf("Client %d connected.\n", i + 1);
//     }

//     while (1) {
//         int current_client = turn;

//         // Ask for input
//         snprintf(buffer, sizeof(buffer), "Your turn! Please enter a valid input (type 'exit' to disconnect): ");
//         send(client_socket[current_client], buffer, strlen(buffer), 0);
//         if(count_possible_places(arr)==1){
//             printf("-----DRAW-----\n");
//             break;
//         }
//         while (1) { // Loop until valid input is received
//             memset(buffer, 0, sizeof(buffer));
//             int valread = read(client_socket[current_client], buffer, BUFFER_SIZE - 1);

//             if (valread <= 0) {
//                 printf("Client %d disconnected.\n", current_client + 1);
//                 close(client_socket[current_client]);
//                 client_socket[current_client] = 0;
//                 break; 
//             }

//             buffer[valread] = '\0';  
//             printf("Received from Client %d: %s\n", current_client + 1, buffer);

//             // Check for exit command
//             if (strcmp(buffer, "exit") == 0) {
//                 printf("Client %d has exited.\n", current_client + 1);
//                 close(client_socket[current_client]);
//                 client_socket[current_client] = 0;
//                 break; 
//             }

//             // Check if the input is valid
//             if (valid(buffer)) {
//                 // if(current_client==0){
//                     int x = (int)buffer[0] - 48;
//                     int y = (int)buffer[2] - 48;
//                     if(check_place(x,y,arr,current_client)){
//                         print_arr(arr);
//                         char *response1 = "Updated the place!\n";
//                         send(client_socket[current_client], response1, strlen(response1), 0);
                
//                         break;
//                     }
//                 print_arr(arr);
//                 char *response2 = "Already filled!\n";
//                 send(client_socket[current_client], response2, strlen(response2), 0);
//                 // break; // Exit the input loop
//             } else {
//                 // If invalid, prompt again char *response2 = "Already filled!\n";
//                 snprintf(buffer, sizeof(buffer), "Invalid input. Please enter a valid input: ");
//                 send(client_socket[current_client], buffer, strlen(buffer), 0);
//             }
//         }
//         int finish = game_completion(arr);
//         if(finish!=0){
//             if(finish==1){
//                 printf("-----Player 1 Won!!-----\n");
//                 snprintf(buffer, sizeof(buffer), "-----Player 1 Won!!-----\n-----Want to play again-----");
//                 send(client_socket[current_client], buffer, strlen(buffer), 0);
//                 send(client_socket[current_client+1], buffer, strlen(buffer), 0);
//             }
//             else if(finish==2){
//                 printf("-----Player 2 Won!!-----\n");
//                 snprintf(buffer, sizeof(buffer), "-----Player 2 Won!!-----\n-----Want to play again-----");
//                 send(client_socket[current_client], buffer, strlen(buffer), 0);
//                 send(client_socket[current_client-1], buffer, strlen(buffer), 0);
//             }
//             // snprintf(buffer, sizeof(buffer), "-----Want to play again-----");
//             // send(client_socket[current_client], buffer, strlen(buffer), 0);
//             // send(client_socket[(current_client+1)%2], buffer, strlen(buffer), 0);
//             printf("came\n");
//             memset(buffer1, 0, sizeof(buffer1));
//             int valread1 = read(client_socket[current_client], buffer1, BUFFER_SIZE - 1);
//             printf("%s\n",buffer1);
//             memset(buffer2, 0, sizeof(buffer2));
//             int valread2 = read(client_socket[current_client], buffer2, BUFFER_SIZE - 1);
//             printf("%s\n",buffer1);
//             if (valread1 <= 0) {
//                 printf("Client %d disconnected.\n", current_client + 1);
//                 close(client_socket[current_client]);
//                 client_socket[current_client] = 0;
//                 break; 
//             }

//             buffer1[valread1] = '\0';  
//             printf("Received from Client %d: %s\n", current_client + 1, buffer);
//             // Check for exit command
//             if (strcmp(buffer, "exit") == 0) {
//                 printf("Client %d has exited.\n", current_client + 1);
//                 close(client_socket[current_client]);
//                 client_socket[current_client] = 0;
//                 break; 
//             }
//             if (valread2 <= 0) {
//                 printf("Client %d disconnected.\n", current_client + 1);
//                 close(client_socket[current_client]);
//                 client_socket[current_client] = 0;
//                 break; 
//             }

//             buffer[valread2] = '\0';  
//             printf("Received from Client %d: %s\n", current_client + 1, buffer);

//             // Check for exit command
//             if (strcmp(buffer, "exit") == 0) {
//                 printf("Client %d has exited.\n", current_client + 1);
//                 close(client_socket[current_client]);
//                 client_socket[current_client] = 0;
//                 break; 
//             }
//             if(strcmp(buffer1,"Yes")==0 && strcmp(buffer2,"Yes")==0){
//                 clean_the_data(arr);
//                 turn=0;
//                 continue;
//                 // break;
//             }
//             else{
//                 printf("-------Game ends-------\n");
//                 char buf[BUFFER_SIZE];
//                 snprintf(buf, sizeof(buf), "exit");
//                 send(client_socket[current_client], buf, strlen(buf), 0);
//                 send(client_socket[(current_client+1)%2], buf, strlen(buf), 0);
//                 break;
//             }
//         }
//         // Switch to the other client's turn
//         turn = (turn + 1) % MAX_CLIENTS;

//         // Handle input from the other client (if any) - currently not using select
//         memset(buffer, 0, sizeof(buffer));
//         // int read_other = read(client_socket[turn], buffer, BUFFER_SIZE - 1);
//         // if (read_other > 0) {
//         //     buffer[read_other] = '\0';  // Null-terminate the buffer
//         //     printf("Ignoring message from Client %d (not their turn): %s\n", turn + 1, buffer);
//         // }
//         fd_set readfds;
//         FD_ZERO(&readfds);
//         FD_SET(client_socket[turn], &readfds);

//         struct timeval timeout;
//         timeout.tv_sec = 0;
//         timeout.tv_usec = 100000; 

//         int activity = select(client_socket[turn] + 1, &readfds, NULL, NULL, &timeout);

//         if (activity > 0 && FD_ISSET(client_socket[turn], &readfds)) {
//             int read_other = read(client_socket[turn], buffer, BUFFER_SIZE - 1);
//             if (read_other > 0) {
//                 buffer[read_other] = '\0';  // Null-terminate the buffer
//                 printf("Ignoring message from Client %d (not their turn): %s\n", turn + 1, buffer);
//             }
//         }
//     }

//     // Close remaining client sockets
//     for (int i = 0; i < MAX_CLIENTS; i++) {
//         if (client_socket[i] != 0) {
//             close(client_socket[i]);
//         }
//     }

//     // Close the server socket
//     close(server_fd);
//     return 0;
// }



// This is working now

// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include <unistd.h>
// #include <arpa/inet.h>
// #include <ctype.h> // Include this for isdigit

// #define PORT 8080
// #define MAX_CLIENTS 2
// #define BUFFER_SIZE 1024

// // Function to validate the input format
// int valid(char* input) {
//     // Check if the input consists of two digits separated by a space
//     if (isdigit(input[0]) && input[1] == ' ' && isdigit(input[2])) {
//         char a = input[0];
//         char b = input[2];
//         if( (a == '1' || a == '2' || a == '3') &&  (b == '1' || b == '2' || b == '3') ){
//             return 1;
//         }
//         return 0;
//     }
//     return 0; // Invalid input
// }

// void print_arr(char arr[][3]){
//     for(int i=0;i<3;i++){
//         for(int j=0;j<3;j++){
//             printf("%c ",arr[i][j]);
//         }
//         printf("\n");
//     }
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

// int game_completion(char arr[][3]){
//     // player 1
//     if((arr[0][0]=='X' && arr[0][1]=='X' && arr[0][2]=='X')){
//         return 1;
//     }
//     else if((arr[1][0]=='X' && arr[1][1]=='X' && arr[1][2]=='X')){
//         return 1;
//     }
//     else if((arr[2][0]=='X' && arr[2][1]=='X' && arr[2][2]=='X')){
//         return 1;
//     }
//     else if((arr[0][0]=='X' && arr[1][0]=='X' && arr[2][0]=='X')){
//         return 1;
//     }
//     else if((arr[0][1]=='X' && arr[1][1]=='X' && arr[2][1]=='X')){
//         return 1;
//     }
//     else if((arr[0][2]=='X' && arr[1][2]=='X' && arr[2][2]=='X')){
//         return 1;
//     }
//     else if((arr[0][0]=='X' && arr[1][1]=='X' && arr[2][2]=='X')){
//         return 1;
//     }
//     else if((arr[0][2]=='X' && arr[1][1]=='X' && arr[2][0]=='X')){
//         return 1;
//     }
//     // player 2
//     else if((arr[0][0]=='O' && arr[0][1]=='O' && arr[0][2]=='O')){
//         return 2;
//     }
//     else if((arr[1][0]=='O' && arr[1][1]=='O' && arr[1][2]=='O')){
//         return 2;
//     }
//     else if((arr[2][0]=='O' && arr[2][1]=='O' && arr[2][2]=='O')){
//         return 2;
//     }
//     else if((arr[0][0]=='O' && arr[1][0]=='O' && arr[2][0]=='O')){
//         return 2;
//     }
//     else if((arr[0][1]=='O' && arr[1][1]=='O' && arr[2][1]=='O')){
//         return 2;
//     }
//     else if((arr[0][2]=='O' && arr[1][2]=='O' && arr[2][2]=='O')){
//         return 2;
//     }
//     else if((arr[0][0]=='O' && arr[1][1]=='O' && arr[2][2]=='O')){
//         return 2;
//     }
//     else if((arr[0][2]=='O' && arr[1][1]=='O' && arr[2][0]=='O')){
//         return 2;
//     }
//     else{
//         return 0;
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
//     if(count==0){
//         return 1; // No places left -> Draw
//     }
//     return 0;
// }

// void clean_the_data(char arr[][3]){
//     for(int i=0;i<3;i++){
//         for(int j=0;j<3;j++){
//             arr[i][j]='a';
//         }
//     }
// }

// int main() {
//     int server_fd, client_socket[MAX_CLIENTS];
//     struct sockaddr_in address;
//     int addrlen = sizeof(address);
//     char buffer[BUFFER_SIZE];
//     int turn = 0;
//     char arr[3][3];
    
//     clean_the_data(arr); // Initialize the board to 'a'

//     // Initialize client sockets
//     for (int i = 0; i < MAX_CLIENTS; i++) {
//         client_socket[i] = 0;
//     }

//     // Create server socket
//     if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
//         perror("Socket creation failed");
//         exit(EXIT_FAILURE);
//     }

//     address.sin_family = AF_INET;
//     address.sin_addr.s_addr = INADDR_ANY;
//     address.sin_port = htons(PORT);

//     // Bind the server socket
//     if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
//         perror("Bind failed");
//         close(server_fd);
//         exit(EXIT_FAILURE);
//     }

//     // Listen for incoming connections
//     if (listen(server_fd, 3) < 0) {
//         perror("Listen failed");
//         close(server_fd);
//         exit(EXIT_FAILURE);
//     }

//     printf("Waiting for client connections...\n");

//     // Accept two clients
//     for (int i = 0; i < MAX_CLIENTS; i++) {
//         if ((client_socket[i] = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen)) < 0) {
//             perror("Accept failed");
//             close(server_fd);
//             exit(EXIT_FAILURE);
//         }
//         printf("Client %d connected.\n", i + 1);
//     }

//     int play_again = 1; // Variable to track if the game should restart

//     while (play_again) {
//         while (1) {
//             int current_client = turn;

//             // Ask for input
//             snprintf(buffer, sizeof(buffer), "Your turn! Please enter a valid input (type 'exit' to disconnect): ");
//             send(client_socket[current_client], buffer, strlen(buffer), 0);
            
//             if(count_possible_places(arr)){
//                 printf("-----DRAW-----\n");
//                 snprintf(buffer, sizeof(buffer), "-----DRAW-----\n");
//                 send(client_socket[0], buffer, strlen(buffer), 0);
//                 send(client_socket[1], buffer, strlen(buffer), 0);
//                 break;
//             }

//             while (1) { // Loop until valid input is received
//                 memset(buffer, 0, sizeof(buffer));
//                 int valread = read(client_socket[current_client], buffer, BUFFER_SIZE - 1);

//                 if (valread <= 0) {
//                     printf("Client %d disconnected.\n", current_client + 1);
//                     close(client_socket[current_client]);
//                     client_socket[current_client] = 0;
//                     play_again = 0;
//                     break;
//                 }

//                 buffer[valread] = '\0';  
//                 printf("Received from Client %d: %s\n", current_client + 1, buffer);

//                 // Check for exit command
//                 if (strcmp(buffer, "exit") == 0) {
//                     printf("Client %d has exited.\n", current_client + 1);
//                     close(client_socket[current_client]);
//                     client_socket[current_client] = 0;
//                     play_again = 0;
//                     break;
//                 }

//                 // Check if the input is valid
//                 if (valid(buffer)) {
//                     int x = (int)buffer[0] - 48;
//                     int y = (int)buffer[2] - 48;
//                     if(check_place(x, y, arr, current_client)){
//                         print_arr(arr);
//                         char *response1 = "Updated the place!\n";
//                         send(client_socket[current_client], response1, strlen(response1), 0);
//                         break;
//                     }
//                     print_arr(arr);
//                     char *response2 = "Already filled!\n";
//                     send(client_socket[current_client], response2, strlen(response2), 0);
//                 } else {
//                     snprintf(buffer, sizeof(buffer), "Invalid input. Please enter a valid input: ");
//                     send(client_socket[current_client], buffer, strlen(buffer), 0);
//                 }
//             }

//             int finish = game_completion(arr);
//             if(finish != 0) {
//                 if(finish == 1) {
//                     printf("-----Player 1 Won!!-----\n");
//                     snprintf(buffer, sizeof(buffer), "-----Player 1 Won!!-----\n");
//                 } else if(finish == 2) {
//                     printf("-----Player 2 Won!!-----\n");
//                     snprintf(buffer, sizeof(buffer), "-----Player 2 Won!!-----\n");
//                 }
//                 send(client_socket[0], buffer, strlen(buffer), 0);
//                 send(client_socket[1], buffer, strlen(buffer), 0);
//                 break;
//             }

//             // Switch to the other client's turn
//             turn = (turn + 1) % MAX_CLIENTS;
//             memset(buffer, 0, sizeof(buffer));
//             fd_set readfds;
//             FD_ZERO(&readfds);
//             FD_SET(client_socket[turn], &readfds);

//             struct timeval timeout;
//             timeout.tv_sec = 0;
//             timeout.tv_usec = 100000; 

//             int activity = select(client_socket[turn] + 1, &readfds, NULL, NULL, &timeout);

//             if (activity > 0 && FD_ISSET(client_socket[turn], &readfds)) {
//                 int read_other = read(client_socket[turn], buffer, BUFFER_SIZE - 1);
//                 if (read_other > 0) {
//                     buffer[read_other] = '\0';  // Null-terminate the buffer
//                     printf("Ignoring message from Client %d (not their turn): %s\n", turn + 1, buffer);
//                 }
//             }
//         }

//         // After game ends, ask both players if they want to play again
//         snprintf(buffer, sizeof(buffer), "Do you want to play again? (Yes/No): ");
//         send(client_socket[0], buffer, strlen(buffer), 0);
//         send(client_socket[1], buffer, strlen(buffer), 0);

//         // Receive responses
//         char response1[BUFFER_SIZE], response2[BUFFER_SIZE];
//         memset(response1, 0, sizeof(response1));
//         memset(response2, 0, sizeof(response2));

//         int valread1 = read(client_socket[0], response1, BUFFER_SIZE - 1);
//         int valread2 = read(client_socket[1], response2, BUFFER_SIZE - 1);

//         response1[valread1] = '\0';
//         response2[valread2] = '\0';

//         if ((strcmp(response1, "Yes") == 0 || strcmp(response1, "yes") == 0) &&
//             (strcmp(response2, "Yes") == 0 || strcmp(response2, "yes") == 0)) {
//             // Both players want to play again, reset the game board
//             clean_the_data(arr);
//             turn = 0; // Reset the turn
//             printf("Restarting the game!\n");
//         } else {
//             play_again = 0;
//             printf("Game over! One or both players do not want to play again.\n");
//         }
//     }

//     // Close remaining client sockets
//     for (int i = 0; i < MAX_CLIENTS; i++) {
//         if (client_socket[i] != 0) {
//             close(client_socket[i]);
//         }
//     }

//     // Close the server socket
//     close(server_fd);
//     return 0;
// }







// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include <unistd.h>
// #include <arpa/inet.h>
// #include <ctype.h> // Include this for isdigit

// #define PORT 8080
// #define MAX_CLIENTS 2
// #define BUFFER_SIZE 1024

// // Function to validate the input format
// int valid(char* input) {
//     // Check if the input consists of two digits separated by a space
//     if (isdigit(input[0]) && input[1] == ' ' && isdigit(input[2])) {
//         char a = input[0];
//         char b = input[2];
//         if( (a == '1' || a == '2' || a == '3') &&  (b == '1' || b == '2' || b == '3') ){
//             return 1;
//         }
//         return 0;
//     }
//     return 0; // Invalid input
// }

// void print_arr(char arr[][3]){
//     for(int i=0;i<3;i++){
//         for(int j=0;j<3;j++){
//             printf("%c ",arr[i][j]);
//         }
//         printf("\n");
//     }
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

// int game_completion(char arr[][3]){
//     // player 1
//     if((arr[0][0]=='X' && arr[0][1]=='X' && arr[0][2]=='X')){
//         return 1;
//     }
//     else if((arr[1][0]=='X' && arr[1][1]=='X' && arr[1][2]=='X')){
//         return 1;
//     }
//     else if((arr[2][0]=='X' && arr[2][1]=='X' && arr[2][2]=='X')){
//         return 1;
//     }
//     else if((arr[0][0]=='X' && arr[1][0]=='X' && arr[2][0]=='X')){
//         return 1;
//     }
//     else if((arr[0][1]=='X' && arr[1][1]=='X' && arr[2][1]=='X')){
//         return 1;
//     }
//     else if((arr[0][2]=='X' && arr[1][2]=='X' && arr[2][2]=='X')){
//         return 1;
//     }
//     else if((arr[0][0]=='X' && arr[1][1]=='X' && arr[2][2]=='X')){
//         return 1;
//     }
//     else if((arr[0][2]=='X' && arr[1][1]=='X' && arr[2][0]=='X')){
//         return 1;
//     }
//     // player 2
//     else if((arr[0][0]=='O' && arr[0][1]=='O' && arr[0][2]=='O')){
//         return 2;
//     }
//     else if((arr[1][0]=='O' && arr[1][1]=='O' && arr[1][2]=='O')){
//         return 2;
//     }
//     else if((arr[2][0]=='O' && arr[2][1]=='O' && arr[2][2]=='O')){
//         return 2;
//     }
//     else if((arr[0][0]=='O' && arr[1][0]=='O' && arr[2][0]=='O')){
//         return 2;
//     }
//     else if((arr[0][1]=='O' && arr[1][1]=='O' && arr[2][1]=='O')){
//         return 2;
//     }
//     else if((arr[0][2]=='O' && arr[1][2]=='O' && arr[2][2]=='O')){
//         return 2;
//     }
//     else if((arr[0][0]=='O' && arr[1][1]=='O' && arr[2][2]=='O')){
//         return 2;
//     }
//     else if((arr[0][2]=='O' && arr[1][1]=='O' && arr[2][0]=='O')){
//         return 2;
//     }
//     else{
//         return 0;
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
//     if(count==0){
//         return 1; // No places left -> Draw
//     }
//     return 0;
// }

// void clean_the_data(char arr[][3]){
//     for(int i=0;i<3;i++){
//         for(int j=0;j<3;j++){
//             arr[i][j]='a';
//         }
//     }
// }

// int main() {
//     int server_fd, client_socket[MAX_CLIENTS];
//     struct sockaddr_in address;
//     int addrlen = sizeof(address);
//     char buffer[BUFFER_SIZE];
//     int turn = 0;
//     char arr[3][3];
    
//     clean_the_data(arr); // Initialize the board to 'a'

//     // Initialize client sockets
//     for (int i = 0; i < MAX_CLIENTS; i++) {
//         client_socket[i] = 0;
//     }

//     // Create server socket
//     if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
//         perror("Socket creation failed");
//         exit(EXIT_FAILURE);
//     }

//     address.sin_family = AF_INET;
//     address.sin_addr.s_addr = INADDR_ANY;
//     address.sin_port = htons(PORT);

//     // Bind the server socket
//     if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
//         perror("Bind failed");
//         close(server_fd);
//         exit(EXIT_FAILURE);
//     }

//     // Listen for incoming connections
//     if (listen(server_fd, 3) < 0) {
//         perror("Listen failed");
//         close(server_fd);
//         exit(EXIT_FAILURE);
//     }

//     printf("Waiting for client connections...\n");

//     // Accept two clients
//     for (int i = 0; i < MAX_CLIENTS; i++) {
//         if ((client_socket[i] = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen)) < 0) {
//             perror("Accept failed");
//             close(server_fd);
//             exit(EXIT_FAILURE);
//         }
//         printf("Client %d connected.\n", i + 1);
//     }

//     int play_again = 1; // Variable to track if the game should restart

//     while (play_again) {
//         while (1) {
//             int current_client = turn;

//             // Ask for input
//             snprintf(buffer, sizeof(buffer), "Your turn! Please enter a valid input (type 'exit' to disconnect): ");
//             send(client_socket[current_client], buffer, strlen(buffer), 0);
            
//             if(count_possible_places(arr)){
//                 printf("-----DRAW-----\n");
//                 snprintf(buffer, sizeof(buffer), "-----DRAW-----\n");
//                 send(client_socket[0], buffer, strlen(buffer), 0);
//                 send(client_socket[1], buffer, strlen(buffer), 0);
//                 break;
//             }

//             while (1) { // Loop until valid input is received
//                 memset(buffer, 0, sizeof(buffer));
//                 int valread = read(client_socket[current_client], buffer, BUFFER_SIZE - 1);

//                 if (valread <= 0) {
//                     printf("Client %d disconnected.\n", current_client + 1);
//                     close(client_socket[current_client]);
//                     client_socket[current_client] = 0;
//                     play_again = 0;
//                     break;
//                 }

//                 buffer[valread] = '\0';  
//                 printf("Received from Client %d: %s\n", current_client + 1, buffer);

//                 // Check for exit command
//                 if (strcmp(buffer, "exit") == 0) {
//                     printf("Client %d has exited.\n", current_client + 1);
//                     close(client_socket[current_client]);
//                     client_socket[current_client] = 0;
//                     play_again = 0;
//                     break;
//                 }

//                 // Check if the input is valid
//                 if (valid(buffer)) {
//                     int x = (int)buffer[0] - 48;
//                     int y = (int)buffer[2] - 48;
//                     if(check_place(x, y, arr, current_client)){
//                         print_arr(arr);
//                         char *response1 = "Updated the place!\n";
//                         send(client_socket[current_client], response1, strlen(response1), 0);
//                         break;
//                     }
//                     print_arr(arr);
//                     char *response2 = "Already filled!\n";
//                     send(client_socket[current_client], response2, strlen(response2), 0);
//                 } else {
//                     snprintf(buffer, sizeof(buffer), "Invalid input. Please enter a valid input: ");
//                     send(client_socket[current_client], buffer, strlen(buffer), 0);
//                 }
//             }

//             int finish = game_completion(arr);
//             if(finish != 0) {
//                 if(finish == 1) {
//                     printf("-----Player 1 Won!!-----\n");
//                     snprintf(buffer, sizeof(buffer), "-----Player 1 Won!!-----\n");
//                 } else if(finish == 2) {
//                     printf("-----Player 2 Won!!-----\n");
//                     snprintf(buffer, sizeof(buffer), "-----Player 2 Won!!-----\n");
//                 }
//                 send(client_socket[0], buffer, strlen(buffer), 0);
//                 send(client_socket[1], buffer, strlen(buffer), 0);
//                 break;
//             }

//             // Switch to the other client's turn
//             turn = (turn + 1) % MAX_CLIENTS;
//         }

//         // After game ends, ask both players if they want to play again
//         snprintf(buffer, sizeof(buffer), "Do you want to play again? (Yes/No): ");
//         send(client_socket[0], buffer, strlen(buffer), 0);
//         send(client_socket[1], buffer, strlen(buffer), 0);

//         // Receive responses
//         char response1[BUFFER_SIZE], response2[BUFFER_SIZE];
//         memset(response1, 0, sizeof(response1));
//         memset(response2, 0, sizeof(response2));

//         int valread1 = read(client_socket[0], response1, BUFFER_SIZE - 1);
//         int valread2 = read(client_socket[1], response2, BUFFER_SIZE - 1);

//         response1[valread1] = '\0';
//         response2[valread2] = '\0';

//         if ((strcmp(response1, "Yes") == 0 || strcmp(response1, "yes") == 0) &&
//             (strcmp(response2, "Yes") == 0 || strcmp(response2, "yes") == 0)) {
//             // Both players want to play again, reset the game board
//             clean_the_data(arr);
//             turn = 0; // Reset the turn
//             printf("Restarting the game!\n");
//         } else {
//             play_again = 0;
//             printf("Game over! One or both players do not want to play again.\n");
//         }
//     }

//     // Close remaining client sockets
//     for (int i = 0; i < MAX_CLIENTS; i++) {
//         if (client_socket[i] != 0) {
//             close(client_socket[i]);
//         }
//     }

//     // Close the server socket
//     close(server_fd);
//     return 0;
// }





// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include <unistd.h>
// #include <arpa/inet.h>
// #include<ctype.h>
// #define PORT 8081
// #define MAX_CLIENTS 2
// #define BUFFER_SIZE 1024



// int valid(char* input){
//     if(isdigit(input[0]) && input[1]==' ' && isdigit(input[2])){
//         return 1;
//     }
//     return 0;
// }
// int main() {
//     int server_fd, client_socket[MAX_CLIENTS];
//     struct sockaddr_in address;
//     int addrlen = sizeof(address);
//     char buffer[BUFFER_SIZE];
//     int turn = 0; 

    
//     for (int i = 0; i < MAX_CLIENTS; i++) {
//         client_socket[i] = 0;
//     }
//     if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
//         perror("Socket creation failed");
//         exit(EXIT_FAILURE);
//     }

//     address.sin_family = AF_INET;
//     address.sin_addr.s_addr = INADDR_ANY;
//     address.sin_port = htons(PORT);

//     if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
//         perror("Bind failed");
//         close(server_fd);
//         exit(EXIT_FAILURE);
//     }

//     if (listen(server_fd, 3) < 0) {
//         perror("Listen failed");
//         close(server_fd);
//         exit(EXIT_FAILURE);
//     }

//     printf("Waiting for client connections...\n");

//     for (int i = 0; i < MAX_CLIENTS; i++) {
//         if ((client_socket[i] = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen)) < 0) {
//             perror("Accept failed");
//             close(server_fd);
//             exit(EXIT_FAILURE);
//         }
//         printf("Client %d connected.\n", i + 1);
//     }

//     while (1) {
//         int current_client = turn;

//         snprintf(buffer, sizeof(buffer), "Your turn! Please enter a valid input (type 'exit' to disconnect): ");
//         send(client_socket[current_client], buffer, strlen(buffer), 0);

//         memset(buffer, 0, sizeof(buffer));
//         int valread = read(client_socket[current_client], buffer, BUFFER_SIZE - 1);

//         if (valread <= 0) {
//             printf("Client %d disconnected.\n", current_client + 1);
//             close(client_socket[current_client]);
//             client_socket[current_client] = 0;
//             break; 
//         }

//         buffer[valread] = '\0';  
//         printf("Received from Client %d: %s\n", current_client + 1, buffer);
//         // if(!vaild(buffer)){
//         //     // Repeat it until valid input
//         // }

//         if (strcmp(buffer, "exit") == 0) {
//             printf("Client %d has exited.\n", current_client + 1);
//             close(client_socket[current_client]);
//             client_socket[current_client] = 0;
//             break;
//         }

//         char *response = "Message received!\n";
//         send(client_socket[current_client], response, strlen(response), 0);

//         turn = (turn + 1) % MAX_CLIENTS;

//         memset(buffer, 0, sizeof(buffer));
//         fd_set readfds;
//         FD_ZERO(&readfds);
//         FD_SET(client_socket[turn], &readfds);

//         struct timeval timeout;
//         timeout.tv_sec = 0;
//         timeout.tv_usec = 100000; 

//         int activity = select(client_socket[turn] + 1, &readfds, NULL, NULL, &timeout);

//         if (activity > 0 && FD_ISSET(client_socket[turn], &readfds)) {
//             int read_other = read(client_socket[turn], buffer, BUFFER_SIZE - 1);
//             if (read_other > 0) {
//                 buffer[read_other] = '\0';  // Null-terminate the buffer
//                 printf("Ignoring message from Client %d (not their turn): %s\n", turn + 1, buffer);
//             }
//         }
//     }

//     for (int i = 0; i < MAX_CLIENTS; i++) {
//         if (client_socket[i] != 0) {
//             close(client_socket[i]);
//         }
//     }

//     close(server_fd);
//     return 0;
// }






// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include <unistd.h>
// #include <arpa/inet.h>

// #define PORT 8080
// #define MAX_CLIENTS 2
// #define BUFFER_SIZE 1024

// int main() {
//     int server_fd, client_socket[MAX_CLIENTS];
//     struct sockaddr_in address;
//     int addrlen = sizeof(address);
//     char buffer[BUFFER_SIZE];
//     int turn = 0; // 0 = Client 1's turn, 1 = Client 2's turn

//     // Initialize client_socket[] to 0
//     for (int i = 0; i < MAX_CLIENTS; i++) {
//         client_socket[i] = 0;
//     }

//     // Create the server socket
//     if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
//         perror("Socket creation failed");
//         exit(EXIT_FAILURE);
//     }

//     address.sin_family = AF_INET;
//     address.sin_addr.s_addr = INADDR_ANY;
//     address.sin_port = htons(PORT);

//     // Bind the server socket to the address and port
//     if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
//         perror("Bind failed");
//         close(server_fd);
//         exit(EXIT_FAILURE);
//     }

//     // Listen for incoming connections
//     if (listen(server_fd, 3) < 0) {
//         perror("Listen failed");
//         close(server_fd);
//         exit(EXIT_FAILURE);
//     }

//     printf("Waiting for client connections...\n");

//     // Accept two clients
//     for (int i = 0; i < MAX_CLIENTS; i++) {
//         if ((client_socket[i] = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen)) < 0) {
//             perror("Accept failed");
//             close(server_fd);
//             exit(EXIT_FAILURE);
//         }
//         printf("Client %d connected.\n", i + 1);
//     }

//     // Main loop to handle input from both clients alternately
//     while (1) {
//         int current_client = turn;  // Whose turn it is

//         // Inform the current client that it's their turn
//         snprintf(buffer, sizeof(buffer), "Your turn! Please enter a valid input (type 'exit' to disconnect): ");
//         send(client_socket[current_client], buffer, strlen(buffer), 0);

//         // Read input from the current client (blocking call)
//         memset(buffer, 0, sizeof(buffer));
//         int valread = read(client_socket[current_client], buffer, BUFFER_SIZE - 1);

//         if (valread <= 0) {
//             // Client disconnected or error
//             printf("Client %d disconnected.\n", current_client + 1);
//             close(client_socket[current_client]);
//             client_socket[current_client] = 0;
//             break;
//         }

//         buffer[valread] = '\0';  // Null-terminate the buffer
//         printf("Received from Client %d: %s\n", current_client + 1, buffer);

//         // Check for "exit" command
//         if (strcmp(buffer, "exit") == 0) {
//             printf("Client %d has exited.\n", current_client + 1);
//             close(client_socket[current_client]);
//             client_socket[current_client] = 0;
//             break;
//         }

//         // Send a response to the current client
//         char *response = "Message received!\n";
//         send(client_socket[current_client], response, strlen(response), 0);

//         // Switch to the other client's turn
//         turn = (turn + 1) % MAX_CLIENTS;

//         // Ignore messages from the other client if they try to send input
//         for (int i = 0; i < MAX_CLIENTS; i++) {
//             if (i != current_client && client_socket[i] != 0) {
//                 memset(buffer, 0, sizeof(buffer));
//                 // Non-blocking read for the wrong client
//                 int wrong_read = read(client_socket[i], buffer, BUFFER_SIZE - 1);
//                 if (wrong_read > 0) {
//                     buffer[wrong_read] = '\0';  // Null-terminate the buffer
//                     printf("Ignoring message from Client %d (not their turn): %s\n", i + 1, buffer);
//                 }
//             }
//         }
//     }

//     // Close remaining client sockets
//     for (int i = 0; i < MAX_CLIENTS; i++) {
//         if (client_socket[i] != 0) {
//             close(client_socket[i]);
//         }
//     }

//     // Close the server socket
//     close(server_fd);
//     return 0;
// }

// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include <unistd.h>
// #include <arpa/inet.h>

// #define PORT 8080
// #define MAX_CLIENTS 2
// #define BUFFER_SIZE 1024

// int main() {
//     int server_fd, client_socket[MAX_CLIENTS];
//     struct sockaddr_in address;
//     int addrlen = sizeof(address);
//     char buffer[BUFFER_SIZE];
//     int turn = 0; // 0 = Client 1's turn, 1 = Client 2's turn

//     // Initialize client_socket[] to 0
//     for (int i = 0; i < MAX_CLIENTS; i++) {
//         client_socket[i] = 0;
//     }

//     // Create the server socket
//     if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
//         perror("Socket creation failed");
//         exit(EXIT_FAILURE);
//     }

//     address.sin_family = AF_INET;
//     address.sin_addr.s_addr = INADDR_ANY;
//     address.sin_port = htons(PORT);

//     // Bind the server socket to the address and port
//     if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
//         perror("Bind failed");
//         close(server_fd);
//         exit(EXIT_FAILURE);
//     }

//     // Listen for incoming connections
//     if (listen(server_fd, 3) < 0) {
//         perror("Listen failed");
//         close(server_fd);
//         exit(EXIT_FAILURE);
//     }

//     printf("Waiting for client connections...\n");

//     // Accept two clients
//     for (int i = 0; i < MAX_CLIENTS; i++) {
//         if ((client_socket[i] = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen)) < 0) {
//             perror("Accept failed");
//             close(server_fd);
//             exit(EXIT_FAILURE);
//         }
//         printf("Client %d connected.\n", i + 1);
//     }

//     // Main loop to handle input from both clients alternately
//     while (1) {
//         int current_client = turn;  // Whose turn it is
//         int other_client = (turn + 1) % MAX_CLIENTS;

//         // Inform the current client that it's their turn
//         snprintf(buffer, sizeof(buffer), "Your turn! Please enter a valid input (type 'exit' to disconnect): ");
//         send(client_socket[current_client], buffer, strlen(buffer), 0);

//         // Read input from the current client (blocking call)
//         memset(buffer, 0, sizeof(buffer));
//         int valread = read(client_socket[current_client], buffer, BUFFER_SIZE - 1);

//         if (valread <= 0) {
//             // Client disconnected or error
//             printf("Client %d disconnected.\n", current_client + 1);
//             close(client_socket[current_client]);
//             client_socket[current_client] = 0;
//             break;
//         }

//         buffer[valread] = '\0';  // Null-terminate the buffer
//         printf("Received from Client %d: %s\n", current_client + 1, buffer);

//         // Check for "exit" command
//         if (strcmp(buffer, "exit") == 0) {
//             printf("Client %d has exited.\n", current_client + 1);
//             close(client_socket[current_client]);
//             client_socket[current_client] = 0;
//             break;
//         }

//         // Send a response to the client
//         char *response = "Message received!\n";
//         send(client_socket[current_client], response, strlen(response), 0);

//         // Switch to the other client's turn
//         turn = other_client;

//         // Check if the other client sent any data during the wrong turn
//         memset(buffer, 0, sizeof(buffer));
//         valread = read(client_socket[other_client], buffer, BUFFER_SIZE - 1);

//         // Discard any data received during the wrong turn
//         if (valread > 0) {
//             buffer[valread] = '\0';
//             printf("Ignoring message from Client %d (not their turn): %s\n", other_client + 1, buffer);
//         }
//     }

//     // Close remaining client sockets
//     for (int i = 0; i < MAX_CLIENTS; i++) {
//         if (client_socket[i] != 0) {
//             close(client_socket[i]);
//         }
//     }

//     // Close the server socket
//     close(server_fd);
//     return 0;
// }
