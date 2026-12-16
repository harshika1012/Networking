
// #include <sys/types.h>
// #include <sys/socket.h>
// #include <netinet/in.h>
// #include <fcntl.h>
// #include <stdio.h>
// #include <string.h>
// #include <stdlib.h>
// #include <unistd.h>

// #define PORT 8080

// int main() {
//     struct sockaddr_in server_address;
//     char buffer[1024] = {0};
//     int socket_fd = socket(AF_INET, SOCK_STREAM, 0);

//     if (socket_fd < 0) {
//         perror("Socket creation failed");
//         exit(EXIT_FAILURE);
//     }

//     server_address.sin_family = AF_INET;
//     server_address.sin_port = htons(PORT);
//     server_address.sin_addr.s_addr = INADDR_ANY;

//     if (connect(socket_fd, (struct sockaddr*)&server_address, sizeof(server_address)) < 0) {
//         perror("Connection failed");
//         exit(EXIT_FAILURE);
//     }

//     printf("Connected to the server. Type 'exit' to quit.\n");

//     while (1) {
//         char user_input[1024];
//         memset(buffer, 0, sizeof(buffer));
//         int valread = read(socket_fd, buffer, sizeof(buffer) - 1);
//         if (valread > 0) {
//             buffer[valread] = '\0';
//             printf("Server: %s\n", buffer);
//         }
//         memset(user_input, 0, sizeof(user_input));

//         printf("Enter message: ");
//         if()
//         fgets(user_input, sizeof(user_input), stdin);
//         user_input[strcspn(user_input, "\n")] = 0; // Remove newline character
        
//         // Send the user input to the server
//         send(socket_fd, user_input, strlen(user_input), 0);

//         // If the user types "exit", close the connection
//         if (strcmp(user_input, "exit") == 0) {
//             printf("Disconnecting from the server...\n");
//             break;
//         }

//     }

//     // Close the socket
//     close(socket_fd);
   
// }


#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/select.h>

#define PORT 8082
#define BUFFER_SIZE  1024

// int check_for_board(char* input){
//     if(input[0]=='a' || input[0]=='X' || input[0]=='O'){
//         return 1;
//     }
//     return 0;
// }

// void print_arr(char* arr){
//     // printf("Size recieved = %ld %s\n",strlen(arr),arr);
//     printf("Score board\n");
//     for(int i=0;i<9;i++){
//         if((i%3)==0 && i>0){
//             printf("\n");
//         }
//         printf("%c ",arr[i]);
//     }
//     printf("\n");
//     return;
// }
int check_for_board(char* input) {
    return strncmp(input, "BOARD:", 6) == 0;  // Check if the message starts with "BOARD:"
}

void print_arr(char* arr) {
    printf("Score board\n");
    for (int i = 6; i < 15; i++) {  // Start from index 6 to skip the "BOARD:" prefix
        if ((i - 6) % 3 == 0 && i > 6) {
            printf("\n");
        }
        printf("%c ", arr[i]);
    }
    printf("\n");
    if(strlen(arr)>15){
        char dst[100];
        strncpy(dst,arr+15,strlen(arr));
        dst[strlen(arr)-15]='\0';
        printf("%s\n",dst);
    }
    return;
}


int main() {
    struct sockaddr_in server_address;
    char buffer[1024] = {0};
    int socket_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (socket_fd < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(PORT);
    server_address.sin_addr.s_addr = INADDR_ANY;

    if (connect(socket_fd, (struct sockaddr*)&server_address, sizeof(server_address)) < 0) {
        perror("Connection failed");
        exit(EXIT_FAILURE);
    }

    printf("Connected to the server. Type 'exit' to quit.\n");

    fd_set read_fds;  // Set of file descriptors to monitor

    while (1) {
        FD_ZERO(&read_fds);  // Clear the set
        FD_SET(socket_fd, &read_fds);  // Add socket to the set
        FD_SET(STDIN_FILENO, &read_fds);  // Add stdin (user input) to the set

        // Monitor both socket and stdin. `select` returns the number of ready descriptors.
        int max_fd = socket_fd > STDIN_FILENO ? socket_fd : STDIN_FILENO;  // Max fd for `select`
        int activity = select(max_fd + 1, &read_fds, NULL, NULL, NULL);

        if (activity < 0) {
            perror("select() error");
            break;
        }

        // Check if the socket has data to read
        if (FD_ISSET(socket_fd, &read_fds)) {
            memset(buffer, 0, sizeof(buffer));
            int valread = read(socket_fd, buffer, sizeof(buffer) - 1);
            if (valread > 0) {
                buffer[valread] = '\0';  // Null-terminate the server's message
                // printf("%s\n",buffer);
                int x = check_for_board(buffer);
                if(x==1){
                    print_arr(buffer);
                }
                else{
                    printf("\nServer: %s\n", buffer);  // Print the data received from the server
                }
            } else if (valread == 0) {
                // Server has closed the connection
                printf("Server disconnected.\n");
                break;
            } else {
                perror("Error reading from server");
                break;
            }
        }

        // Check if there is user input to read
        if (FD_ISSET(STDIN_FILENO, &read_fds)) {
            char user_input[1024];
            memset(user_input, 0, sizeof(user_input));
            fgets(user_input, sizeof(user_input), stdin);
            user_input[strcspn(user_input, "\n")] = 0;  // Remove newline character

            // If the user types "exit", close the connection
            if (strcmp(user_input, "exit") == 0) {
                printf("Disconnecting from the server...\n");
                break;
            }

            // Send the user input to the server
            send(socket_fd, user_input, strlen(user_input), 0);
        }
    }

    // Close the socket
    close(socket_fd);
    return 0;
}


// int main() {
//     struct sockaddr_in server_address;
//     char buffer[BUFFER_SIZE] = {0};
//     int socket_fd = socket(AF_INET, SOCK_STREAM, 0);

//     if (socket_fd < 0) {
//         perror("Socket creation failed");
//         exit(EXIT_FAILURE);
//     }

//     server_address.sin_family = AF_INET;
//     server_address.sin_port = htons(PORT);
//     server_address.sin_addr.s_addr = INADDR_ANY;

//     if (connect(socket_fd, (struct sockaddr*)&server_address, sizeof(server_address)) < 0) {
//         perror("Connection failed");
//         exit(EXIT_FAILURE);
//     }

//     printf("Connected to the server. Type 'exit' to quit.\n");

//     fd_set read_fds;

//     while (1) {
//         FD_ZERO(&read_fds);  
//         FD_SET(socket_fd, &read_fds);  
//         FD_SET(STDIN_FILENO, &read_fds);  

//         int max_fd = socket_fd > STDIN_FILENO ? socket_fd : STDIN_FILENO;
//         int activity = select(max_fd + 1, &read_fds, NULL, NULL, NULL);

//         if (activity < 0) {
//             perror("select() error");
//             break;
//         }

//         // Check if the socket has data to read
//         if (FD_ISSET(socket_fd, &read_fds)) {
//             memset(buffer, 0, sizeof(buffer));  // Clear the buffer
//             int valread = 0;
//             char temp_buffer[BUFFER_SIZE] = {0};
            
//             // Read the data in one call
//             valread = read(socket_fd, temp_buffer, sizeof(temp_buffer) - 1);
            
//             if (valread > 0) {
//                 temp_buffer[valread] = '\0';  // Null-terminate the server's message
                
//                 // Check if it's a game board and print accordingly
//                 if (check_for_board(temp_buffer)) {
//                     print_arr(temp_buffer);  // Print as a 3x3 board
//                 } else {
//                     printf("\nServer: %s\n", temp_buffer);  // Print the server's message
//                 }
//             } else if (valread == 0) {
//                 // Server has closed the connection
//                 printf("Server disconnected.\n");
//                 break;
//             } else {
//                 perror("Error reading from server");
//                 break;
//             }
//         }

//         // Check if there is user input to read
//         if (FD_ISSET(STDIN_FILENO, &read_fds)) {
//             char user_input[BUFFER_SIZE];
//             memset(user_input, 0, sizeof(user_input));
//             fgets(user_input, sizeof(user_input), stdin);
//             user_input[strcspn(user_input, "\n")] = 0;  // Remove newline character

//             // If the user types "exit", close the connection
//             if (strcmp(user_input, "exit") == 0) {
//                 printf("Disconnecting from the server...\n");
//                 break;
//             }

//             // Send the user input to the server
//             send(socket_fd, user_input, strlen(user_input), 0);
//         }
//     }

//     // Close the socket
//     close(socket_fd);
//     return 0;
// }



// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include <unistd.h>
// #include <arpa/inet.h>
// #include <ctype.h>

// #define PORT 8082
// #define MAX_CLIENTS 2
// #define BUFFER_SIZE 1024

// // Function to send the full buffer to the client
// int send_full(int socket, char *buffer, size_t length) {
//     size_t total_sent = 0;
//     while (total_sent < length) {
//         ssize_t sent = send(socket, buffer + total_sent, length - total_sent, 0);
//         if (sent == -1) {
//             perror("send failed");
//             return -1;
//         }
//         total_sent += sent;
//     }
//     return 0;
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

//     int play_again = 1;

//     while (play_again) {
         
//         while (1) {
//             int current_client = turn; // Keep track of which client’s turn it is

//             snprintf(buffer, sizeof(buffer), "Your turn! Please enter a valid input (type 'exit' to disconnect): ");
//             send(client_socket[current_client], buffer, strlen(buffer), 0);

//             if (count_possible_places(arr)) {
//                 printf("-----DRAW-----\n");
//                 snprintf(buffer, sizeof(buffer), "-----DRAW-----\n");
//                 send(client_socket[0], buffer, strlen(buffer), 0);
//                 send(client_socket[1], buffer, strlen(buffer), 0);
//                 break;
//             }

//             while (1) { // Loop until valid input is received from the current player
//                 fd_set readfds;
//                 FD_ZERO(&readfds);
//                 FD_SET(client_socket[current_client], &readfds);  // Monitor the current client's input
//                 FD_SET(client_socket[(current_client + 1) % MAX_CLIENTS], &readfds);  // Also monitor the other client to discard their input

//                 struct timeval timeout;
//                 timeout.tv_sec = 0;
//                 timeout.tv_usec = 100000;

//                 int activity = select(FD_SETSIZE, &readfds, NULL, NULL, &timeout);

//                 if (activity < 0) {
//                     perror("select() error");
//                     break;
//                 }

//                 if (FD_ISSET(client_socket[current_client], &readfds)) {  // Handle input from current player
//                     memset(buffer, 0, sizeof(buffer));
//                     int valread = read(client_socket[current_client], buffer, BUFFER_SIZE - 1);

//                     if (valread <= 0) {
//                         printf("Client %d disconnected.\n", current_client + 1);
//                         close(client_socket[current_client]);
//                         client_socket[current_client] = 0;
//                         play_again = 0;
//                         break;
//                     }

//                     buffer[valread] = '\0';
//                     printf("Received from Client %d: %s\n", current_client + 1, buffer);

//                     if (strcmp(buffer, "exit") == 0) {
//                         printf("Client %d has exited.\n", current_client + 1);
//                         close(client_socket[current_client]);
//                         client_socket[current_client] = 0;
//                         play_again = 0;
//                         break;
//                     }

//                     // Validate and process the input
//                     if (valid(buffer)) {
//                         int x = (int)buffer[0] - 48;
//                         int y = (int)buffer[2] - 48;
//                         if (check_place(x, y, arr, current_client)) {
//                             print_arr(arr);
//                             char *response1 = "Updated board!\n";
//                             // char response1
//                             send(client_socket[0], response1, strlen(response1), 0);
//                             send(client_socket[1], response1, strlen(response1), 0);
//                             break; // Valid move was made, exit the inner loop
//                         } else {
//                             char *response2 = "Already filled!\n";
//                             send(client_socket[current_client], response2, strlen(response2), 0);
//                         }
//                     } else {
//                         snprintf(buffer, sizeof(buffer), "Invalid input. Please enter a valid input: ");
//                         send(client_socket[current_client], buffer, strlen(buffer), 0);
//                     }
//                 }

//                 // If input is received from the other client, discard it
//                 if (FD_ISSET(client_socket[(current_client + 1) % MAX_CLIENTS], &readfds)) {
//                     memset(buffer, 0, sizeof(buffer));
//                     int valread = read(client_socket[(current_client + 1) % MAX_CLIENTS], buffer, BUFFER_SIZE - 1);
//                     if (valread > 0) {
//                         buffer[valread] = '\0';
//                         printf("Ignoring message from Client %d (not their turn): %s\n", (current_client + 2), buffer);
//                     }
//                 }
//             }

//             // Check for game completion after a valid move
//             int finish = game_completion(arr);
//             if (finish != 0) {
//                 if (finish == 1) {
//                     printf("-----Player 1 Won!!-----\n");
//                     snprintf(buffer, sizeof(buffer), "-----Player 1 Won!!-----\n");
//                 } else if (finish == 2) {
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

//         snprintf(buffer, sizeof(buffer), "Do you want to play again? (Yes/No): ");
//         send_full(client_socket[0], buffer, strlen(buffer));
//         send_full(client_socket[1], buffer, strlen(buffer));

//         char response1[BUFFER_SIZE], response2[BUFFER_SIZE];
//         memset(response1, 0, sizeof(response1));
//         memset(response2, 0, sizeof(response2));

//         int valread1 = read(client_socket[0], response1, BUFFER_SIZE - 1);
//         int valread2 = read(client_socket[1], response2, BUFFER_SIZE - 1);

//         response1[valread1] = '\0';
//         response2[valread2] = '\0';

//         if ((strcmp(response1, "Yes") == 0 || strcmp(response1, "yes") == 0) &&
//             (strcmp(response2, "Yes") == 0 || strcmp(response2, "yes") == 0)) {
//             clean_the_data(arr);
//             turn = 0;
//             printf("Restarting the game!\n");
//         } else {
//             play_again = 0;
//             printf("Game over! One or both players do not want to play again.\n");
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