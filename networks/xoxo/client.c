// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include <unistd.h>
// #include <arpa/inet.h>
// #include <netinet/in.h>

// #define PORT 8082
// #define BUFFER_SIZE 1024

// int main() {
//     int sock_fd;
//     struct sockaddr_in server_address;
//     char buffer[BUFFER_SIZE];
//     int valread;

//     // Create socket
//     if ((sock_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
//         perror("Socket creation error");
//         return -1;
//     }

//     // Set server address
//     server_address.sin_family = AF_INET;
//     server_address.sin_port = htons(PORT);

//     // Convert IPv4 address from text to binary form
//     if (inet_pton(AF_INET, "127.0.0.1", &server_address.sin_addr) <= 0) {
//         perror("Invalid address / Address not supported");
//         return -1;
//     }

//     // Connect to server
//     if (connect(sock_fd, (struct sockaddr *)&server_address, sizeof(server_address)) < 0) {
//         perror("Connection Failed");
//         return -1;
//     }

//     printf("Connected to the server. Type 'exit' to quit.\n");

//     while (1) {
//         // Receive message from server
//         memset(buffer, 0, BUFFER_SIZE);
//         valread = read(sock_fd, buffer, BUFFER_SIZE - 1);

//         if (valread <= 0) {
//             printf("Server disconnected.\n");
//             break;
//         }

//         buffer[valread] = '\0';
//         printf("%s", buffer);

//         // Get user input
//         memset(buffer, 0, BUFFER_SIZE);
//         fgets(buffer, BUFFER_SIZE - 1, stdin);

//         // Send input to server
//         send(sock_fd, buffer, strlen(buffer), 0);

//         // Check if the user wants to exit
//         if (strncmp(buffer, "exit", 4) == 0) {
//             printf("Exiting.\n");
//             break;
//         }

//         // Receive acknowledgment from server
//         memset(buffer, 0, BUFFER_SIZE);
//         valread = read(sock_fd, buffer, BUFFER_SIZE - 1);

//         if (valread <= 0) {
//             printf("Server disconnected.\n");
//             break;
//         }

//         buffer[valread] = '\0';
//         printf("%s", buffer);
//     }

//     close(sock_fd);
//     return 0;
// }








#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

#define PORT 8081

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

    while (1) {
        char user_input[1024];
        memset(user_input, 0, sizeof(user_input));

        printf("Enter message: ");
        fgets(user_input, sizeof(user_input), stdin);
        user_input[strcspn(user_input, "\n")] = 0; // Remove newline character

        // Send the user input to the server
        send(socket_fd, user_input, strlen(user_input), 0);

        // If the user types "exit", close the connection
        if (strcmp(user_input, "exit") == 0) {
            printf("Disconnecting from the server...\n");
            break;
        }

        // Receive the response from the server
        memset(buffer, 0, sizeof(buffer));
        int valread = read(socket_fd, buffer, sizeof(buffer) - 1);
        if (valread > 0) {
            buffer[valread] = '\0';
            printf("Server: %s\n", buffer);
        }
    }

    // Close the socket
    close(socket_fd);
   

}    


// // #include<sys/types.h>
// // #include<sys/socket.h>
// // #include<netinet/in.h>
// // #include<fcntl.h>
// // #include <stdio.h>
// // #include <string.h>
// // #include<stdlib.h>
// // #include<unistd.h>

// // #define CONNECTION_PORT 3500

// // int main() {
// //     struct sockaddr_in server_address;
// //     char* message = "This is a message from the client";
// //     char recieve_buffer[100];
// //     int socket_descriptor = socket(AF_INET, SOCK_STREAM, 0);

// //     if (socket_descriptor < 0) {
// //         perror("Socket creation failed");
// //         exit(EXIT_FAILURE);
// //     }

// //     int status = 0;
// //     server_address.sin_family = AF_INET;
// //     server_address.sin_port = htons(CONNECTION_PORT);
// //     server_address.sin_addr.s_addr = INADDR_ANY;
// //     server_address.sin_zero[8] = '\0';

// //     status = connect(socket_descriptor, (struct sockaddr*)&server_address, sizeof(server_address));
// //     if (status < 0) {
// //         perror("Couldn't connect with the server");
// //         exit(EXIT_FAILURE);
// //     }

// //     write(socket_descriptor, message, strlen(message));
// //     read(socket_descriptor, recieve_buffer, 100);
// //     printf("Message from server: %s\n", recieve_buffer);

// //     close(socket_descriptor);
// //     return 0;
// // }






// // // provides required data types
// // #include<sys/types.h>
// // // has address families and socket functions
// // #include<sys/socket.h>
// // // has the sockaddr_in structure
// // #include<netinet/in.h>
// // // header for reading and write functions
// // #include<fcntl.h>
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
// // // structure to represent the address
// //     struct sockaddr_in server_address;
// // // Message to be sent to the server
// //     char* message="This is a message from the client";
// // // storage buffer to receive messages
// //     char recieve_buffer[100];
// // // create an Ipv4 and TCP socket
// //     int socket_descriptor = socket(AF_INET,SOCK_STREAM,0);
// // // Check whether the socket is created successfully
// //     if(socket_descriptor<0)
// //    {
// //         perror("Socket creation failed");
// //         exit(EXIT_FAILURE);
// //    }  
// //     int status=0;
// // // initialize address structure for binding
// //     server_address.sin_family = AF_INET;
// //     server_address.sin_port = htons(CONNECTION_PORT);
// // // set address to any address available
// //    server_address.sin_addr.s_addr =INADDR_ANY;
// //     server_address.sin_zero[8]='\0';
// // // connect to the server
// //     status=connect(socket_descriptor,(struct sockaddr*)&server_address, sizeof(server_address));
// //     if(status<0)
// //    {
// //         perror("Couldn't connect with the server");
// //         exit(EXIT_FAILURE);
// //    }    
// // // send message to the server
// //     write(socket_descriptor, message, strlen(message));
// // //receive a message from the server
// //     read(socket_descriptor, recieve_buffer, 100);
// //     printf("Message from server: %s\n", recieve_buffer);
// // // terminate the socket connection
// //     close(socket_descriptor);
// //     return 0;
// // }

