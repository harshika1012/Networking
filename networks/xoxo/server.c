#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <ctype.h> // Include this for isdigit

#define PORT 8080
#define MAX_CLIENTS 2
#define BUFFER_SIZE 1024

// Function to validate the input format
int valid(char* input) {
    // Check if the input consists of two digits separated by a space
    if (isdigit(input[0]) && input[1] == ' ' && isdigit(input[2])) {
        char a = input[0];
        char b = input[2];
        if( (a == '1' || a == '2' || a == '3') &&  (b == '1' || b == '2' || b == '3') ){
            return 1;
        }
        return 0;
    }
    return 0; // Invalid input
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
            // if(count>1){
            //     return 0;
            // }
        }
    }
    if(count==1){
        return 1;
    }
    return 0;
    
}
int main() {
    int server_fd, client_socket[MAX_CLIENTS];
    struct sockaddr_in address;
    int addrlen = sizeof(address);
    char buffer[BUFFER_SIZE];
    int turn = 0;
    char arr[3][3];
    for(int i=0;i<3;i++){
        for(int j=0;j<3;j++){
            arr[i][j] = 'a';
        }
    }
    // print_arr(arr);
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

    while (1) {
        int current_client = turn;

        // Ask for input
        snprintf(buffer, sizeof(buffer), "Your turn! Please enter a valid input (type 'exit' to disconnect): ");
        send(client_socket[current_client], buffer, strlen(buffer), 0);
        if(count_possible_places(arr)==1){

        }
        while (1) { // Loop until valid input is received
            memset(buffer, 0, sizeof(buffer));
            int valread = read(client_socket[current_client], buffer, BUFFER_SIZE - 1);

            if (valread <= 0) {
                printf("Client %d disconnected.\n", current_client + 1);
                close(client_socket[current_client]);
                client_socket[current_client] = 0;
                break; 
            }

            buffer[valread] = '\0';  
            printf("Received from Client %d: %s\n", current_client + 1, buffer);

            // Check for exit command
            if (strcmp(buffer, "exit") == 0) {
                printf("Client %d has exited.\n", current_client + 1);
                close(client_socket[current_client]);
                client_socket[current_client] = 0;
                break; 
            }

            // Check if the input is valid
            if (valid(buffer)) {
                // if(current_client==0){
                    int x = (int)buffer[0] - 48;
                    int y = (int)buffer[2] - 48;
                    if(check_place(x,y,arr,current_client)){
                        print_arr(arr);
                        char *response1 = "Updated the place!\n";
                        send(client_socket[current_client], response1, strlen(response1), 0);
                
                        break;
                    }
                print_arr(arr);
                char *response2 = "Already filled!\n";
                send(client_socket[current_client], response2, strlen(response2), 0);
                // break; // Exit the input loop
            } else {
                // If invalid, prompt again
                snprintf(buffer, sizeof(buffer), "Invalid input. Please enter a valid input: ");
                send(client_socket[current_client], buffer, strlen(buffer), 0);
            }
        }
        int finish = game_completion(arr);
        if(finish!=0){
            if(finish==1){
                printf("-----Player 1 Won!!-----\n");
                snprintf(buffer, sizeof(buffer), "-----Player 1 Won!!-----");
                send(client_socket[current_client], buffer, strlen(buffer), 0);
                send(client_socket[current_client+1], buffer, strlen(buffer), 0);
            }
            else if(finish==2){
                printf("-----Player 2 Won!!-----\n");
                snprintf(buffer, sizeof(buffer), "-----Player 2 Won!!-----");
                send(client_socket[current_client], buffer, strlen(buffer), 0);
                send(client_socket[current_client-1], buffer, strlen(buffer), 0);
            }
            snprintf(buffer, sizeof(buffer), "-----Want to play again-----");
            send(client_socket[current_client], buffer, strlen(buffer), 0);
            send(client_socket[(current_client+1)%2], buffer, strlen(buffer), 0);
        }
        // Switch to the other client's turn
        turn = (turn + 1) % MAX_CLIENTS;

        // Handle input from the other client (if any) - currently not using select
        memset(buffer, 0, sizeof(buffer));
        // int read_other = read(client_socket[turn], buffer, BUFFER_SIZE - 1);
        // if (read_other > 0) {
        //     buffer[read_other] = '\0';  // Null-terminate the buffer
        //     printf("Ignoring message from Client %d (not their turn): %s\n", turn + 1, buffer);
        // }
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(client_socket[turn], &readfds);

        struct timeval timeout;
        timeout.tv_sec = 0;
        timeout.tv_usec = 100000; 

        int activity = select(client_socket[turn] + 1, &readfds, NULL, NULL, &timeout);

        if (activity > 0 && FD_ISSET(client_socket[turn], &readfds)) {
            int read_other = read(client_socket[turn], buffer, BUFFER_SIZE - 1);
            if (read_other > 0) {
                buffer[read_other] = '\0';  // Null-terminate the buffer
                printf("Ignoring message from Client %d (not their turn): %s\n", turn + 1, buffer);
            }
        }
    }

    // Close remaining client sockets
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (client_socket[i] != 0) {
            close(client_socket[i]);
        }
    }

    // Close the server socket
    close(server_fd);
    return 0;
}















// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include <unistd.h>
// #include <arpa/inet.h>
// #include <ctype.h>

// #define PORT 8082
// #define MAX_CLIENTS 2
// #define BUFFER_SIZE 1024

// // Function to validate if input is a valid integer
// int is_valid_input(char *input) {
//     // Remove newline character if present
//     input[strcspn(input, "\n")] = 0;

//     // Check if the input is an integer
//     for (int i = 0; input[i] != '\0'; i++) {
//         if (!isdigit(input[i])) {
//             return 0;  // Invalid input
//         }
//     }
//     return 1;  // Valid input
// }

// int main() {
//     int server_fd, client_socket[MAX_CLIENTS], valread;
//     struct sockaddr_in address;
//     int addrlen = sizeof(address);
//     char buffer[BUFFER_SIZE];
//     int turn = 0;  // 0 for Client 1, 1 for Client 2

//     // Initialize client sockets
//     for (int i = 0; i < MAX_CLIENTS; i++) {
//         client_socket[i] = 0;
//     }

//     // Create socket file descriptor
//     if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
//         perror("Socket failed");
//         exit(EXIT_FAILURE);
//     }

//     // Bind to port
//     address.sin_family = AF_INET;
//     address.sin_addr.s_addr = INADDR_ANY;  // Any incoming interface
//     address.sin_port = htons(PORT);

//     if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
//         perror("Bind failed");
//         close(server_fd);
//         exit(EXIT_FAILURE);
//     }

//     // Listen for clients
//     if (listen(server_fd, MAX_CLIENTS) < 0) {
//         perror("Listen");
//         close(server_fd);
//         exit(EXIT_FAILURE);
//     }
//     printf("Server listening on port %d\n", PORT);

//     // Accept two clients
//     for (int i = 0; i < MAX_CLIENTS; i++) {
//         if ((client_socket[i] = accept(server_fd, (struct sockaddr *)&address, (socklen_t *)&addrlen)) < 0) {
//             perror("Accept");
//             close(server_fd);
//             exit(EXIT_FAILURE);
//         }
//         printf("Client %d connected\n", i + 1);
//     }

//     // Main loop to alternate between clients
//     while (1) {
//         int current_client = turn;  // Whose turn it is
//         int other_client = (turn + 1) % MAX_CLIENTS;

//         // Inform the current client that it's their turn
//         snprintf(buffer, sizeof(buffer), "Your turn! Please enter a valid integer: ");
//         send(client_socket[current_client], buffer, strlen(buffer), 0);

//         // Loop until valid input is received from the current client
//         while (1) {
//             memset(buffer, 0, sizeof(buffer));

//             // Read input from the current client (blocking call)
//             valread = read(client_socket[current_client], buffer, BUFFER_SIZE - 1);

//             if (valread <= 0) {
//                 // Client disconnected or error
//                 printf("Client %d disconnected\n", current_client + 1);
//                 close(client_socket[current_client]);
//                 client_socket[current_client] = 0;
//                 break;
//             }

//             buffer[valread] = '\0';  // Null-terminate the buffer
//             printf("Received from Client %d: %s\n", current_client + 1, buffer);

//             // Check for "exit" command
//             if (strcmp(buffer, "exit") == 0) {
//                 printf("Client %d has exited.\n", current_client + 1);
//                 close(client_socket[current_client]);
//                 client_socket[current_client] = 0;
//                 break;
//             }

//             // Validate the input
//             if (is_valid_input(buffer)) {
//                 // Send acknowledgment to the client
//                 char *response = "Valid input received.\n";
//                 send(client_socket[current_client], response, strlen(response), 0);

//                 printf("Client %d provided valid input: %s\n", current_client + 1, buffer);

//                 // Switch to the other client's turn
//                 turn = other_client;
//                 break;  // Exit the validation loop and proceed to the next client
//             } else {
//                 // Send error message to the client
//                 char *error_msg = "Invalid input. Please enter a valid integer: ";
//                 send(client_socket[current_client], error_msg, strlen(error_msg), 0);
//                 printf("Invalid input from Client %d. Prompting again.\n", current_client + 1);
//                 // Continue the loop to get input again from the same client
//             }
//         }

//         // Check if any client has disconnected
//         if (client_socket[0] == 0 || client_socket[1] == 0) {
//             printf("One of the clients has disconnected. Ending the session.\n");
//             break;
//         }
//     }

//     // Close remaining client sockets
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
// #include <sys/socket.h>
// #include <sys/types.h>
// #include <netinet/in.h>
// #include <sys/select.h>

// #define PORT 8080
// #define MAX_CLIENTS 2
// #define BUFFER_SIZE 1024

// int main() {
//     int server_fd, client_socket[MAX_CLIENTS];
//     struct sockaddr_in address;
//     int addrlen = sizeof(address);
//     char buffer[BUFFER_SIZE] = {0};
//     fd_set readfds;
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
//         exit(EXIT_FAILURE);
//     }

//     // Listen for incoming connections
//     if (listen(server_fd, 3) < 0) {
//         perror("Listen failed");
//         exit(EXIT_FAILURE);
//     }

//     printf("Waiting for client connections...\n");

//     // Accept two clients
//     for (int i = 0; i < MAX_CLIENTS; i++) {
//         if ((client_socket[i] = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen)) < 0) {
//             perror("Accept failed");
//             exit(EXIT_FAILURE);
//         }
//         printf("Client %d connected.\n", i + 1);
//     }

//     // Main loop to handle input from both clients alternately
//     while (1) {
//         FD_ZERO(&readfds);

//         // Add both client sockets to the set
//         for (int i = 0; i < MAX_CLIENTS; i++) {
//             FD_SET(client_socket[i], &readfds);
//         }

//         // Wait for activity on either socket
//         int activity = select(FD_SETSIZE, &readfds, NULL, NULL, NULL);
//         if (activity < 0) {
//             perror("Select error");
//             exit(EXIT_FAILURE);
//         }

//         int current_client = turn;  // Determine whose turn it is

//         // Check if it's the correct client's turn
//         if (FD_ISSET(client_socket[current_client], &readfds)) {
//             memset(buffer, 0, BUFFER_SIZE);
//             int valread = read(client_socket[current_client], buffer, BUFFER_SIZE - 1);

//             if (valread > 0) {
//                 buffer[valread] = '\0';  // Null-terminate the buffer
//                 printf("Message from Client %d: %s\n", current_client + 1, buffer);

//                 // Check if the message is "exit" to terminate the connection
//                 if (strcmp(buffer, "exit") == 0) {
//                     printf("Client %d has disconnected.\n", current_client + 1);
//                     close(client_socket[current_client]);
//                     client_socket[current_client] = 0;
//                     break;
//                 }

//                 // Send a response to the client
//                 char *response = "Message received!";
//                 send(client_socket[current_client], response, strlen(response), 0);

//                 // Switch to the other client's turn
//                 turn = (turn + 1) % MAX_CLIENTS;
//             }
//         } else {
//             // Check if the wrong client is sending data
//             int wrong_client = (current_client + 1) % MAX_CLIENTS;
//             if (FD_ISSET(client_socket[wrong_client], &readfds)) {
//                 // Read the data from the wrong client, but discard it
//                 memset(buffer, 0, BUFFER_SIZE);
//                 int valread = read(client_socket[wrong_client], buffer, BUFFER_SIZE - 1);
//                 if (valread > 0) {
//                     buffer[valread] = '\0';
//                     printf("Ignoring message from Client %d (not their turn): %s\n", wrong_client + 1, buffer);
//                 }

//                 // Discard the wrong client's message and continue waiting for the correct client
//                 printf("Waiting for Client %d's input...\n", current_client + 1);

//                 // Clear the wrong client's socket from the set to avoid getting stuck
//                 FD_CLR(client_socket[wrong_client], &readfds);
//             }
//         }
//     }

//     // Close the server socket
//     close(server_fd);
//     return 0;
// }








#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <sys/select.h>

#define PORT 8081
#define MAX_CLIENTS 2
#define BUFFER_SIZE 1024

int main() {
    int server_fd, client_socket[MAX_CLIENTS];
    struct sockaddr_in address;
    int addrlen = sizeof(address);
    char buffer[BUFFER_SIZE] = {0};
    fd_set readfds;
    int turn = 0; // 0 = Client 1's turn, 1 = Client 2's turn

    // Initialize client_socket[] to 0
    for (int i = 0; i < MAX_CLIENTS; i++) {
        client_socket[i] = 0;
    }

    // Create the server socket
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    // Bind the server socket to the address and port
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("Bind failed");
        exit(EXIT_FAILURE);
    }

    // Listen for incoming connections
    if (listen(server_fd, 3) < 0) {
        perror("Listen failed");
        exit(EXIT_FAILURE);
    }

    printf("Waiting for client connections...\n");

    // Accept two clients
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if ((client_socket[i] = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen)) < 0) {
            perror("Accept failed");
            exit(EXIT_FAILURE);
        }
        printf("Client %d connected.\n", i + 1);
    }

    // Main loop to handle input from both clients alternately
    while (1) {
        FD_ZERO(&readfds);

        // Add both client sockets to the set
        for (int i = 0; i < MAX_CLIENTS; i++) {
            FD_SET(client_socket[i], &readfds);
        }

        // Wait for activity on either socket
        int activity = select(FD_SETSIZE, &readfds, NULL, NULL, NULL);
        if (activity < 0) {
            perror("Select error");
            exit(EXIT_FAILURE);
        }

        int current_client = turn;  // Determine whose turn it is

        // Check if it's the correct client's turn
        if (FD_ISSET(client_socket[current_client], &readfds)) {
            memset(buffer, 0, BUFFER_SIZE);
            int valread = read(client_socket[current_client], buffer, BUFFER_SIZE - 1);

            if (valread > 0) {
                buffer[valread] = '\0';  // Null-terminate the buffer
                printf("Message from Client %d: %s\n", current_client + 1, buffer);

                // Check if the message is "exit" to terminate the connection
                if (strcmp(buffer, "exit") == 0) {
                    printf("Client %d has disconnected.\n", current_client + 1);
                    close(client_socket[current_client]);
                    client_socket[current_client] = 0;
                    break;
                }

                // Send a response to the client
                char *response = "Message received!";
                send(client_socket[current_client], response, strlen(response), 0);

                // Switch to the other client's turn
                turn = (turn + 1) % MAX_CLIENTS;
            }
        } else {
            // Check if the wrong client is sending data
            int wrong_client = (current_client + 1) % MAX_CLIENTS;
            if (FD_ISSET(client_socket[wrong_client], &readfds)) {
                // Read the data from the wrong client, but discard it
                memset(buffer, 0, BUFFER_SIZE);
                int valread = read(client_socket[wrong_client], buffer, BUFFER_SIZE - 1);
                if (valread > 0) {
                    buffer[valread] = '\0';
                    printf("Ignoring message from Client %d (not their turn): %s\n", wrong_client + 1, buffer);
                }

                // Discard the wrong client's message and continue waiting for the correct client
                printf("Waiting for Client %d's input...\n", current_client + 1);
            }
        }
    }

    // Close the server socket
    close(server_fd);
    return 0;
}



// // #include <sys/types.h>
// // #include <sys/socket.h>
// // #include <netinet/in.h>
// // #include <fcntl.h>
// // #include <stdio.h>
// // #include <string.h>
// // #include <stdlib.h>
// // #include <unistd.h>

// // #define CONNECTION_PORT 3500

// // int main()
// // {
// //     int socket_descriptor;
// //     int client_socket;
// //     char storage_buffer[80];
// //     int length_of_address;
// //     int option_value = 1;
// //     struct sockaddr_in server_address;
// //     struct sockaddr_in connection_address;
// //     char* message = "This is a message from the server";

// //     socket_descriptor = socket(AF_INET, SOCK_STREAM, 0);
// //     if (socket_descriptor < 0) {
// //         perror("Socket creation failed");
// //         exit(EXIT_FAILURE);
// //     }

// //     int status = setsockopt(socket_descriptor, SOL_SOCKET, SO_REUSEADDR, &option_value, sizeof(option_value));
// //     if (status < 0) {
// //         perror("Couldn't set options");
// //         exit(EXIT_FAILURE);
// //     }

// //     server_address.sin_family = AF_INET;
// //     server_address.sin_port = htons(CONNECTION_PORT);
// //     server_address.sin_addr.s_addr = INADDR_ANY;
// //     server_address.sin_zero[8] = '\0';

// //     status = bind(socket_descriptor, (struct sockaddr*)&server_address, sizeof(struct sockaddr));
// //     if (status < 0) {
// //         perror("Couldn't bind socket");
// //         exit(EXIT_FAILURE);
// //     }

// //     status = listen(socket_descriptor, 4);
// //     if (status < 0) {
// //         perror("Couldn't listen for connections");
// //         exit(EXIT_FAILURE);
// //     }

// //     length_of_address = sizeof(connection_address);
// //     client_socket = accept(socket_descriptor, (struct sockaddr*)&connection_address, &length_of_address);
// //     if (client_socket < 0) {
// //         perror("Couldn't establish connection with client");
// //         exit(EXIT_FAILURE);
// //     }

// //     int bytes_read = read(client_socket, storage_buffer, 80);
// //     storage_buffer[bytes_read] = '\0';
// //     printf("Message from client: %s \n", storage_buffer);

// //     send(client_socket, message, strlen(message), 0);

// //     close(socket_descriptor);
// //     close(client_socket);

// //     return 0;
// // }






// // // provides required data types
// // #include <sys/types.h>
// // // holds address family and socket functions
// // #include <sys/socket.h>
// // // has the sockaddr_in structure
// // #include <netinet/in.h>
// // // has functions for read and write operations
// // #include <fcntl.h>
// // // basic C header
// // #include <stdio.h>
// // // header to help with strings
// // #include <string.h>
// // // has macros such as EXIT_FAILURE
// // #include<stdlib.h>
// // #include<unistd.h>
// // // port through which connection is to be made
// // #define CONNECTION_PORT 3500

// // int main()
// // {
// // // server socket 
// //     int socket_descriptor;
// // // socket created by the bind function
// //     int client_socket;
// // // buffer to store message
// //     char storage_buffer[80];
// //     int length_of_address;
// // // option value for respective option_name
// //     int option_value=1;
// // // server and client address structures
// //     struct sockaddr_in server_address;
// //     struct sockaddr_in connection_address;
// //     char* message = "This is a message from the server";
// // // creating the socket with IPv4 domain and TCP protocol
// //     socket_descriptor = socket(AF_INET, SOCK_STREAM, 0);
// // // Check if the socket is created successfully
// //     if(socket_descriptor<0)
// //    {
// //         perror("Socket creation failed");
// // // EXIT_FAILURE is a macro used to indicate unsuccessful execution of the program
// //         exit(EXIT_FAILURE);
// //    }     
// // // set options for the socket
// //     int status=setsockopt(socket_descriptor, SOL_SOCKET,SO_REUSEADDR , &option_value,sizeof(option_value));
// // // check if options are set successfully
// //     if(status<0){
// //         perror("Couldn't set options");
// //         exit(EXIT_FAILURE);
// //     }
// // //  initializing structure elements for address
// //     server_address.sin_family = AF_INET;
// // // convert port to network byte order using htons
// //     server_address.sin_port = htons(CONNECTION_PORT);
// // // any address available
// //     server_address.sin_addr.s_addr = INADDR_ANY;
// // // Assigning null character to the last index of the character array
// //     server_address.sin_zero[8]='\0';
// // // bind the socket with the values address and port from the sockaddr_in structure
// //     status=bind(socket_descriptor, (struct sockaddr*)&server_address, sizeof(struct sockaddr));
// // // check if the binding was successful
// //     if(status<0){
// //         perror("Couldn't bind socket");
// //         exit(EXIT_FAILURE);
// //     }
// // // listen on specified port with a maximum of 4 requests
// //     status=listen(socket_descriptor,4);
// // // check if the socket is listening successfully
// //     if(status<0){
// //         perror("Couldn't listen for connections");
// //         exit(EXIT_FAILURE);
// //     }
// //     length_of_address = sizeof(connection_address);
// // // accept connection signals from the client
// //     client_socket = accept(socket_descriptor, (struct sockaddr*)&connection_address, &length_of_address);
// // // check if the server is accepting the signals from the client
// //     if(client_socket<0){
// //         perror("Couldn't establish connection with client");
// //         exit(EXIT_FAILURE);
// //     }
// // // Receive data sent by the client
// //    int bytes_read= read(client_socket, storage_buffer, 80);
// // // set the last index of the character array as a null character
// //     storage_buffer[bytes_read] = '\0';
// //     printf("Message from client: %s \n",storage_buffer);
// // // Send data to the client
// //     send(client_socket, message, strlen(message), 0);
// // // Close all the sockets created 
// //     close(socket_descriptor);
// //     close(client_socket);
// //     return 0;
// // }



