
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include<sys/time.h>

#define CHUNK_SIZE 5
#define TIMEOUT_SEC 0
#define TIMEOUT_USEC 100000 // 0.1 seconds timeout
#define MAX_MESSAGE_SIZE 1024 // Maximum size for user input message
#define MAX_RETRIES 5 // Maximum number of retries for each chunk

char *red = "\033[0;31m";
    char *green = "\033[0;32m";
    char *yellow = "\033[0;33m";
    char *blue = "\033[0;34m";
    char *magenta = "\033[0;35m";
    char *cyan = "\033[0;36m";
    char *reset = "\033[0m";
// Structure to represent each data chunk
struct DataPacket {
    int seq_num;    // Sequence number of the chunk
    int total_chunks;  // Total number of chunks
    char data[CHUNK_SIZE]; // Data chunk
};

// Structure to represent the acknowledgment
struct AckPacket {
    int seq_num; // Sequence number of the acknowledged chunk
};

// Function to create a socket
int create_socket() {
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }
    return sockfd;
}

// Function to receive chunks and send acknowledgment
void receive_chunks(int sockfd, struct sockaddr_in *sender_addr) {
    struct DataPacket packet;
    struct AckPacket ack;
    socklen_t addr_len = sizeof(*sender_addr);

    char message[1024] = {0}; 
    int received_chunks = 0;
    int total_chunks = -1;
    int proper_count = 0;
    while (1) {
        ssize_t packet_size = recvfrom(sockfd, &packet, sizeof(packet), 0, (struct sockaddr*)sender_addr, &addr_len);
        if (packet_size > 0) {
            // First time receiving the total chunk number
            if (total_chunks == -1) {
                total_chunks = packet.total_chunks;
                printf("Expecting %d chunks in total\n", total_chunks);
            }

            printf("%sReceived chunk %d%s %s%s%s\n",green, packet.seq_num,reset ,blue,packet.data,reset);
            // memcpy(message + packet.seq_num * CHUNK_SIZE, packet.data, 
            //        (packet.seq_num == total_chunks - 1) ? (strlen(packet.data) % CHUNK_SIZE) : CHUNK_SIZE);
             memcpy(message + packet.seq_num * CHUNK_SIZE, packet.data, CHUNK_SIZE);
            // Send ACK for the received chunk (skip every third ACK for testing)
            if (received_chunks != 3) {  // Skip every third ACK
                ack.seq_num = packet.seq_num;
                proper_count++;
                printf("Sending ACK for chunk %d\n", ack.seq_num);
                if (sendto(sockfd, &ack, sizeof(ack), 0, (struct sockaddr*)sender_addr, addr_len) < 0) {
                    perror("Failed to send ACK");
                }
            } else {
                printf("%sSkipping ACK for chunk %d%s\n",red, packet.seq_num,reset); // For debugging
            }

            received_chunks++;

            // If all chunks are received, break out of the loop
            if (proper_count == total_chunks) {
                break;
            }
        } else {
            perror("Failed to receive data");
        }
    }

    printf("All chunks received. Message: %s%s%s\n",yellow, message,reset);
}

// void configure_timeout(int sockfd) {
//     struct timeval timeout;
//     timeout.tv_sec = TIMEOUT_SEC;
//     timeout.tv_usec = TIMEOUT_USEC;
//     if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
//         perror("Setting socket timeout failed");
//         exit(EXIT_FAILURE);
//     }
// }

void configure_timeout(int sockfd, int enable) {
    struct timeval timeout;
    if (enable) {
        timeout.tv_sec = TIMEOUT_SEC;
        timeout.tv_usec = TIMEOUT_USEC;
    } else {
        timeout.tv_sec = 0;
        timeout.tv_usec = 0;
    }

    if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
        perror("Setting socket timeout failed");
        exit(EXIT_FAILURE);
    }
}
// Function to send chunks with retransmission logic
void send_chunks(int sockfd, struct sockaddr_in *receiver_addr, char *message, int msg_len) {
    int total_chunks = (msg_len + CHUNK_SIZE - 1) / CHUNK_SIZE; // Calculate total number of chunks
    printf("%sTotal no. of chuncks to be sent = %d%s\n",magenta,total_chunks,reset);
    struct DataPacket packet;
    struct AckPacket ack;
    socklen_t addr_len = sizeof(*receiver_addr);

    for (int i = 0; i < total_chunks; i++) {
        packet.seq_num = i;
        packet.total_chunks = total_chunks;
        // memcpy(packet.data, message + i * CHUNK_SIZE, 
        //        (i == total_chunks - 1) ? (msg_len % CHUNK_SIZE) : CHUNK_SIZE);
        memcpy(packet.data, message + i * CHUNK_SIZE, CHUNK_SIZE);
        int retries = 0;
        int ack_received = 0;

        while (!ack_received) {  // till we gt ack , 
            // Skip sending every 3rd chunk for testing purposes
            if ((i + 1) % 3 != 0 || retries > 0) {
                printf("Sending chunk %d (Attempt %d)\n", packet.seq_num, retries + 1);
                if (sendto(sockfd, &packet, sizeof(packet), 0, (struct sockaddr*)receiver_addr, addr_len) < 0) {
                    perror("Sendto failed");
                    exit(EXIT_FAILURE);
                }
            } else {
                printf("Skipping initial send of chunk %d for testing\n", packet.seq_num);
            }
             printf("Sending chunk %d (Attempt %d) with data %s%s%s\n", packet.seq_num, retries + 1,yellow,packet.data,reset);
                if (sendto(sockfd, &packet, sizeof(packet), 0, (struct sockaddr*)receiver_addr, addr_len) < 0) {
                    perror("Sendto failed");
                    exit(EXIT_FAILURE);
                }

            // Wait for acknowledgment
            ssize_t ack_size = recvfrom(sockfd, &ack, sizeof(ack), 0, (struct sockaddr*)receiver_addr, &addr_len);
            if (ack_size > 0 && ack.seq_num == i) {
                printf("%sReceived ACK for chunk %d%s\n",green, ack.seq_num,reset);
                ack_received = 1;
            } else {
                printf("%sTimeout or incorrect ACK for chunk %d%s\n",red, i,reset);
                retries++;
            }
        }

        if (!ack_received) {
            printf("Failed to receive ACK for chunk %d after %d attempts. Giving up.\n", i, MAX_RETRIES);
            // You might want to handle this failure case (e.g., abort the transfer)
        }
    }
}

int main() {
    int sockfd = create_socket();

    struct sockaddr_in receiver_addr;
    receiver_addr.sin_family = AF_INET;
    receiver_addr.sin_port = htons(8081); // Port number
    receiver_addr.sin_addr.s_addr = INADDR_ANY;

    // if (bind(sockfd, (struct sockaddr*)&sender_addr, sizeof(sender_addr)) < 0) {
    //     perror("Bind failed");
    //     exit(EXIT_FAILURE);
    // }

    // receive_chunks(sockfd, &sender_addr);
    int toggle = 0;
    while(1){
        if(toggle==0){
            configure_timeout(sockfd,0);
            printf("%s==========Sending==========%s\n",yellow,reset);
            char message[MAX_MESSAGE_SIZE];
            printf("Enter the message to send: ");
            fgets(message, MAX_MESSAGE_SIZE, stdin);
            message[strcspn(message, "\n")] = 0; // Remove trailing newline

            int message_len = strlen(message);

            configure_timeout(sockfd,1); // Configure timeout for retransmission
            send_chunks(sockfd, &receiver_addr, message, message_len);
            toggle = 1;
        }
        else if(toggle == 1){
            configure_timeout(sockfd,0);
            printf("%s==========Listening==========%s\n",yellow,reset);
            receive_chunks(sockfd, &receiver_addr);
            toggle = 0;
        }
    }

    close(sockfd);
    return 0;
}


// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include <unistd.h>
// #include <arpa/inet.h>
// #include <sys/time.h>

// #define CHUNK_SIZE 5
// #define WINDOW_SIZE 5
// #define TIMEOUT_SEC 0
// #define TIMEOUT_USEC 100000 // 0.1 seconds timeout
// #define MAX_MESSAGE_SIZE 1024 // Maximum size for user input message
// #define MAX_RETRIES 5 // Maximum number of retries for each chunk


//     char *red = "\033[0;31m";
//     char *green = "\033[0;32m";
//     char *yellow = "\033[0;33m";
//     char *blue = "\033[0;34m";
//     char *magenta = "\033[0;35m";
//     char *cyan = "\033[0;36m";
//     char *reset = "\033[0m";
// // Structure to represent each data chunk
// struct DataPacket {
//     int seq_num;    // Sequence number of the chunk
//     int total_chunks;  // Total number of chunks
//     char data[CHUNK_SIZE]; // Data chunk
// };

// // Structure to represent the acknowledgment
// struct AckPacket {
//     int seq_num; // Sequence number of the acknowledged chunk
// };

// // Function to create a socket
// int create_socket() {
//     int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
//     if (sockfd < 0) {
//         perror("Socket creation failed");
//         exit(EXIT_FAILURE);
//     }
//     return sockfd;
// }

// // Function to configure socket timeout for retransmission
// // void configure_timeout(int sockfd) {
// //     struct timeval timeout;
// //     timeout.tv_sec = TIMEOUT_SEC;
// //     timeout.tv_usec = TIMEOUT_USEC;
// //     if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
// //         perror("Setting socket timeout failed");
// //         exit(EXIT_FAILURE);
// //     }
// // }

// void configure_timeout(int sockfd, int enable) {
//     struct timeval timeout;
//     if (enable) {
//         timeout.tv_sec = TIMEOUT_SEC;
//         timeout.tv_usec = TIMEOUT_USEC;
//     } else {
//         timeout.tv_sec = 0;
//         timeout.tv_usec = 0;
//     }

//     if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
//         perror("Setting socket timeout failed");
//         exit(EXIT_FAILURE);
//     }
// }
// void send_chunks(int sockfd, struct sockaddr_in *receiver_addr, char *message, int msg_len) {
//     int total_chunks = (msg_len + CHUNK_SIZE - 1) / CHUNK_SIZE; // Calculate total number of chunks
//     printf("Total chunks to be sent = %d\n", total_chunks);

//     struct DataPacket packet;
//     struct AckPacket ack;
//     socklen_t addr_len = sizeof(*receiver_addr);

//     int base = 0;  // The base of the window (first chunk not acknowledged yet)
//     int next_seq_num = 0;  // The next chunk to send
//     int ack_received[total_chunks];  // Track received ACKs
//     memset(ack_received, 0, sizeof(ack_received));  // Initialize all to 0 (no ACKs received)

//     struct timeval tv;
//     tv.tv_sec = TIMEOUT_SEC;
//     tv.tv_usec = 0;

//     fd_set readfds;

//     while (base < total_chunks) {
//         // Send all the chunks within the current window
//         while (next_seq_num < base + WINDOW_SIZE && next_seq_num < total_chunks) {
//             packet.seq_num = next_seq_num;
//             packet.total_chunks = total_chunks;

//             // Handle the last chunk: send only the remaining data
//             int chunk_size = (next_seq_num == total_chunks - 1) ? (msg_len % CHUNK_SIZE) : CHUNK_SIZE;
//             memcpy(packet.data, message + next_seq_num * CHUNK_SIZE, chunk_size);

//             printf("Sending chunk %d: %.*s\n", packet.seq_num, chunk_size, packet.data);  // Print only the actual data
//             if (sendto(sockfd, &packet, sizeof(packet), 0, (struct sockaddr*)receiver_addr, addr_len) < 0) {
//                 perror("Sendto failed");
//                 exit(EXIT_FAILURE);
//             }

//             next_seq_num++;  // Move to the next chunk to send
//         }

//         // Wait for ACKs
//         FD_ZERO(&readfds);
//         FD_SET(sockfd, &readfds);

//         // Wait for ACK or timeout
//         int activity = select(sockfd + 1, &readfds, NULL, NULL, &tv);
//         if (activity > 0 && FD_ISSET(sockfd, &readfds)) {
//             // Receive ACK
//             ssize_t ack_size = recvfrom(sockfd, &ack, sizeof(ack), 0, (struct sockaddr*)receiver_addr, &addr_len);
//             if (ack_size > 0 && ack.seq_num >= base && ack.seq_num < base + WINDOW_SIZE) {
//                 printf("Received ACK for chunk %d\n", ack.seq_num);
//                 ack_received[ack.seq_num] = 1;  // Mark as acknowledged

//                 // Slide window forward if the base chunk is acknowledged
//                 while (ack_received[base]) {
//                     base++;
//                     if (base >= total_chunks) {
//                         break;  // All chunks acknowledged, transmission complete
//                     }
//                 }
//             } else {
//                 printf("Received invalid or out-of-window ACK\n");
//             }
//         } else {
//             // Timeout: Retransmit unacknowledged chunks in the window
//             printf("Timeout occurred. Retransmitting unacknowledged chunks in the window...\n");
//             for (int i = base; i < next_seq_num && i < total_chunks; i++) {
//                 if (!ack_received[i]) {
//                     int chunk_size = (i == total_chunks - 1) ? (msg_len % CHUNK_SIZE) : CHUNK_SIZE;
//                     packet.seq_num = i;
//                     memcpy(packet.data, message + i * CHUNK_SIZE, chunk_size);

//                     printf("Retransmitting chunk %d: %.*s\n", packet.seq_num, chunk_size, packet.data);
//                     if (sendto(sockfd, &packet, sizeof(packet), 0, (struct sockaddr*)receiver_addr, addr_len) < 0) {
//                         perror("Retransmission failed");
//                         exit(EXIT_FAILURE);
//                     }
//                 }
//             }
//         }
//     }

//     printf("All chunks successfully sent and acknowledged.\n");
// }

// // Receiver function
// void receive_chunks(int sockfd, struct sockaddr_in *sender_addr) {
//     struct DataPacket packet;
//     struct AckPacket ack;
//     socklen_t addr_len = sizeof(*sender_addr);

//     char message[1024] = {0};  // Assuming the total message size won't exceed 1024
//     int received_chunks = 0;
//     int total_chunks = -1;

//     while (1) {
//         ssize_t packet_size = recvfrom(sockfd, &packet, sizeof(packet), 0, (struct sockaddr*)sender_addr, &addr_len);
//         if (packet_size > 0) {
//             // First time receiving the total chunk number
//             if (total_chunks == -1) {
//                 total_chunks = packet.total_chunks;
//                 printf("Expecting %d chunks in total\n", total_chunks);
//             }

//             // Handle chunk reception
//             int chunk_size = (packet.seq_num == total_chunks - 1) ? (strlen(packet.data) % CHUNK_SIZE) : CHUNK_SIZE;
//             printf("Received chunk %d: %.*s\n", packet.seq_num, chunk_size, packet.data);
//             memcpy(message + packet.seq_num * CHUNK_SIZE, packet.data, chunk_size);

//             // Send ACK
//             ack.seq_num = packet.seq_num;
//             printf("Sending ACK for chunk %d\n", ack.seq_num);
//             if (sendto(sockfd, &ack, sizeof(ack), 0, (struct sockaddr*)sender_addr, addr_len) < 0) {
//                 perror("Failed to send ACK");
//             }

//             received_chunks++;
//             if (received_chunks == total_chunks) {
//                 break;  // All chunks received
//             }
//         } else {
//             perror("Failed to receive data");
//         }
//     }

//     printf("All chunks received. Message: %s\n", message);
// }


// // Function to send chunks with retransmission logic
// // void send_chunks(int sockfd, struct sockaddr_in *receiver_addr, char *message, int msg_len) {
// //     int total_chunks = (msg_len + CHUNK_SIZE - 1) / CHUNK_SIZE; // Calculate total number of chunks
// //     printf("%sTotal no. of chuncks to be sent = %d%s\n",magenta,total_chunks,reset);
// //     struct DataPacket packet;
// //     struct AckPacket ack;
// //     socklen_t addr_len = sizeof(*receiver_addr);

// //     for (int i = 0; i < total_chunks; i++) {
// //         packet.seq_num = i;
// //         packet.total_chunks = total_chunks;
// //         // memcpy(packet.data, message + i * CHUNK_SIZE, 
// //         //        (i == total_chunks - 1) ? (msg_len % CHUNK_SIZE) : CHUNK_SIZE);
// //         memcpy(packet.data, message + i * CHUNK_SIZE, CHUNK_SIZE);
// //         int retries = 0;
// //         int ack_received = 0;

// //         while (!ack_received) {  // till we gt ack , 
// //             // Skip sending every 3rd chunk for testing purposes
// //             // if ((i + 1) % 3 != 0 || retries > 0) {
// //             //     printf("Sending chunk %d (Attempt %d)\n", packet.seq_num, retries + 1);
// //             //     if (sendto(sockfd, &packet, sizeof(packet), 0, (struct sockaddr*)receiver_addr, addr_len) < 0) {
// //             //         perror("Sendto failed");
// //             //         exit(EXIT_FAILURE);
// //             //     }
// //             // } else {
// //             //     printf("Skipping initial send of chunk %d for testing\n", packet.seq_num);
// //             // }
// //              printf("Sending chunk %d (Attempt %d) with data %s%s%s\n", packet.seq_num, retries + 1,yellow,packet.data,reset);
// //                 if (sendto(sockfd, &packet, sizeof(packet), 0, (struct sockaddr*)receiver_addr, addr_len) < 0) {
// //                     perror("Sendto failed");
// //                     exit(EXIT_FAILURE);
// //                 }

// //             // Wait for acknowledgment
// //             ssize_t ack_size = recvfrom(sockfd, &ack, sizeof(ack), 0, (struct sockaddr*)receiver_addr, &addr_len);
// //             if (ack_size > 0 && ack.seq_num == i) {
// //                 printf("%sReceived ACK for chunk %d%s\n",green, ack.seq_num,reset);
// //                 ack_received = 1;
// //             } else {
// //                 printf("%sTimeout or incorrect ACK for chunk %d%s\n",red, i,reset);
// //                 retries++;
// //             }
// //         }

// //         if (!ack_received) {
// //             printf("Failed to receive ACK for chunk %d after %d attempts. Giving up.\n", i, MAX_RETRIES);
// //             // You might want to handle this failure case (e.g., abort the transfer)
// //         }
// //     }
// // }

// // void receive_chunks(int sockfd, struct sockaddr_in *sender_addr) {
// //     struct DataPacket packet;
// //     struct AckPacket ack;
// //     socklen_t addr_len = sizeof(*sender_addr);

// //     char message[1024] = {0}; 
// //     int received_chunks = 0;
// //     int total_chunks = -1;
// //     int proper_count = 0;
// //     while (1) {
// //         ssize_t packet_size = recvfrom(sockfd, &packet, sizeof(packet), 0, (struct sockaddr*)sender_addr, &addr_len);
// //         if (packet_size > 0) {
// //             // First time receiving the total chunk number
// //             if (total_chunks == -1) {
// //                 total_chunks = packet.total_chunks;
// //                 printf("Expecting %d chunks in total\n", total_chunks);
// //             }

// //             printf("%sReceived chunk %d%s %s%s%s\n",green, packet.seq_num,reset ,blue,packet.data,reset);
// //             // memcpy(message + packet.seq_num * CHUNK_SIZE, packet.data, 
// //             //        (packet.seq_num == total_chunks - 1) ? (strlen(packet.data) % CHUNK_SIZE) : CHUNK_SIZE);
// //              memcpy(message + packet.seq_num * CHUNK_SIZE, packet.data, CHUNK_SIZE);
// //             // Send ACK for the received chunk (skip every third ACK for testing)
// //             if (received_chunks != 3) {  // Skip every third ACK
// //                 ack.seq_num = packet.seq_num;
// //                 proper_count++;
// //                 printf("Sending ACK for chunk %d\n", ack.seq_num);
// //                 if (sendto(sockfd, &ack, sizeof(ack), 0, (struct sockaddr*)sender_addr, addr_len) < 0) {
// //                     perror("Failed to send ACK");
// //                 }
// //             } else {
// //                 printf("%sSkipping ACK for chunk %d%s\n",red, packet.seq_num,reset); // For debugging
// //             }

// //             received_chunks++;

// //             // If all chunks are received, break out of the loop
// //             if (proper_count == total_chunks) {
// //                 break;
// //             }
// //         } else {
// //             perror("Failed to receive data");
// //         }
// //     }

// //     printf("All chunks received. Message: %s%s%s\n",yellow, message,reset);
// // }
// int main() {
//     int sockfd = create_socket();

//     struct sockaddr_in sender_addr;
//     sender_addr.sin_family = AF_INET;
//     sender_addr.sin_port = htons(8081); // Same port number
//     sender_addr.sin_addr.s_addr = INADDR_ANY;
//      // Receiver's address

//     if (bind(sockfd, (struct sockaddr*)&sender_addr, sizeof(sender_addr)) < 0) {
//         perror("Bind failed");
//         exit(EXIT_FAILURE);
//     } else {
//         printf("Server is listening on port 8083\n");  // Add this line to confirm server is bound and ready
//     }

//     // Take input from the user
//     int toggle = 0;
//     while(1){
//         if(toggle == 1){
//             configure_timeout(sockfd,0);
//             printf("%s==========Sending==========%s\n",yellow,reset);
//             char message[MAX_MESSAGE_SIZE];
//             printf("Enter the message to send: ");
//             fgets(message, MAX_MESSAGE_SIZE, stdin);
//             message[strcspn(message, "\n")] = 0; // Remove trailing newline

//             int message_len = strlen(message);

//             configure_timeout(sockfd,1); // Configure timeout for retransmission
//             send_chunks(sockfd, &sender_addr, message, message_len);
//             toggle = 0;
//         }
//         else if(toggle == 0){
//             configure_timeout(sockfd,0);
//             printf("%s==========Listening==========%s\n",yellow,reset);
//             receive_chunks(sockfd,&sender_addr);
//             toggle = 1;
//         }
//     }
//     close(sockfd);
//     return 0;
// }

// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include <unistd.h>
// #include <arpa/inet.h>
// #include <sys/time.h>

// #define CHUNK_SIZE 5
// #define TIMEOUT_SEC 0
// #define TIMEOUT_USEC 100000 // 0.1 seconds timeout
// #define MAX_MESSAGE_SIZE 1024 // Maximum size for user input message
// #define MAX_RETRIES 5 // Maximum number of retries for each chunk


//     char *red = "\033[0;31m";
//     char *green = "\033[0;32m";
//     char *yellow = "\033[0;33m";
//     char *blue = "\033[0;34m";
//     char *magenta = "\033[0;35m";
//     char *cyan = "\033[0;36m";
//     char *reset = "\033[0m";
// // Structure to represent each data chunk
// struct DataPacket {
//     int seq_num;    // Sequence number of the chunk
//     int total_chunks;  // Total number of chunks
//     char data[CHUNK_SIZE]; // Data chunk
// };

// // Structure to represent the acknowledgment
// struct AckPacket {
//     int seq_num; // Sequence number of the acknowledged chunk
// };

// // Function to create a socket
// int create_socket() {
//     int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
//     if (sockfd < 0) {
//         perror("Socket creation failed");
//         exit(EXIT_FAILURE);
//     }
//     return sockfd;
// }

// // Function to configure socket timeout for retransmission
// void configure_timeout(int sockfd) {
//     struct timeval timeout;
//     timeout.tv_sec = TIMEOUT_SEC;
//     timeout.tv_usec = TIMEOUT_USEC;
//     if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
//         perror("Setting socket timeout failed");
//         exit(EXIT_FAILURE);
//     }
// }

// // Function to send chunks with retransmission logic
// void send_chunks(int sockfd, struct sockaddr_in *receiver_addr, char *message, int msg_len) {
//     int total_chunks = (msg_len + CHUNK_SIZE - 1) / CHUNK_SIZE; // Calculate total number of chunks
//     printf("%sTotal no. of chuncks to be sent = %d%s\n",magenta,total_chunks,reset);
//     struct DataPacket packet;
//     struct AckPacket ack;
//     socklen_t addr_len = sizeof(*receiver_addr);

//     for (int i = 0; i < total_chunks; i++) {
//         packet.seq_num = i;
//         packet.total_chunks = total_chunks;
//         // memcpy(packet.data, message + i * CHUNK_SIZE, 
//         //        (i == total_chunks - 1) ? (msg_len % CHUNK_SIZE) : CHUNK_SIZE);
//         memcpy(packet.data, message + i * CHUNK_SIZE, CHUNK_SIZE);
//         int retries = 0;
//         int ack_received = 0;

//         while (!ack_received) {  // till we gt ack , 
//             // Skip sending every 3rd chunk for testing purposes
//             if ((i + 1) % 3 != 0 || retries > 0) {
//                 printf("Sending chunk %d (Attempt %d)\n", packet.seq_num, retries + 1);
//                 if (sendto(sockfd, &packet, sizeof(packet), 0, (struct sockaddr*)receiver_addr, addr_len) < 0) {
//                     perror("Sendto failed");
//                     exit(EXIT_FAILURE);
//                 }
//             } else {
//                 printf("Skipping initial send of chunk %d for testing\n", packet.seq_num);
//             }
//             //  printf("Sending chunk %d (Attempt %d) with data %s%s%s\n", packet.seq_num, retries + 1,yellow,packet.data,reset);
//             //     if (sendto(sockfd, &packet, sizeof(packet), 0, (struct sockaddr*)receiver_addr, addr_len) < 0) {
//             //         perror("Sendto failed");
//             //         exit(EXIT_FAILURE);
//             //     }

//             // Wait for acknowledgment
//             ssize_t ack_size = recvfrom(sockfd, &ack, sizeof(ack), 0, (struct sockaddr*)receiver_addr, &addr_len);
//             if (ack_size > 0 && ack.seq_num == i) {
//                 printf("%sReceived ACK for chunk %d%s\n",green, ack.seq_num,reset);
//                 ack_received = 1;
//             } else {
//                 printf("%sTimeout or incorrect ACK for chunk %d%s\n",red, i,reset);
//                 retries++;
//             }
//         }

//         if (!ack_received) {
//             printf("Failed to receive ACK for chunk %d after %d attempts. Giving up.\n", i, MAX_RETRIES);
//             // You might want to handle this failure case (e.g., abort the transfer)
//         }
//     }
// }

// int main() {
//     int sockfd = create_socket();

//     struct sockaddr_in receiver_addr;
//     receiver_addr.sin_family = AF_INET;
//     receiver_addr.sin_port = htons(8083); // Port number
//     receiver_addr.sin_addr.s_addr = inet_addr("127.0.0.1"); // Receiver's address

//     // Take input from the user
//     char message[MAX_MESSAGE_SIZE];
//     printf("Enter the message to send: ");
//     fgets(message, MAX_MESSAGE_SIZE, stdin);
//     message[strcspn(message, "\n")] = 0; // Remove trailing newline

//     int message_len = strlen(message);

//     configure_timeout(sockfd); // Configure timeout for retransmission
//     send_chunks(sockfd, &receiver_addr, message, message_len);

//     close(sockfd);
//     return 0;
// }


// #include <stdio.h>
// // #include <stdlib.h>
// // #include <string.h>
// // #include <unistd.h>
// // #include <arpa/inet.h>

// // #define CHUNK_SIZE 5
// // #define TIMEOUT_SEC 0
// // #define TIMEOUT_USEC 100000 // 0.1 seconds timeout
// // #define MAX_MESSAGE_SIZE 1024 // Maximum size for user input message

// // // Structure to represent each data chunk
// // struct DataPacket {
// //     int seq_num;    // Sequence number of the chunk
// //     int total_chunks;  // Total number of chunks
// //     char data[CHUNK_SIZE]; // Data chunk
// // };

// // // Structure to represent the acknowledgment
// // struct AckPacket {
// //     int seq_num; // Sequence number of the acknowledged chunk
// // };

// // // Function to create a socket
// // int create_socket() {
// //     int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
// //     if (sockfd < 0) {
// //         perror("Socket creation failed");
// //         exit(EXIT_FAILURE);
// //     }
// //     return sockfd;
// // }

// // // Function to configure socket timeout for retransmission
// // void configure_timeout(int sockfd) {
// //     struct timeval timeout;
// //     timeout.tv_sec = TIMEOUT_SEC;
// //     timeout.tv_usec = TIMEOUT_USEC;
// //     if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
// //         perror("Setting socket timeout failed");
// //         exit(EXIT_FAILURE);
// //     }
// // }

// // // Function to send chunks with retransmission logic
// // void send_chunks(int sockfd, struct sockaddr_in *receiver_addr, char *message, int msg_len) {
// //     int total_chunks = (msg_len + CHUNK_SIZE - 1) / CHUNK_SIZE; // Calculate total number of chunks
// //     struct DataPacket packet;
// //     struct AckPacket ack;
// //     socklen_t addr_len = sizeof(*receiver_addr);

// //     for (int i = 0; i < total_chunks; i++) {
// //         packet.seq_num = i;
// //         packet.total_chunks = total_chunks;
// //         memcpy(packet.data, message + i * CHUNK_SIZE, CHUNK_SIZE); // Copy the chunk

// //         // Send the chunk without waiting for ACK for the previous chunk
// //         printf("Sending chunk %d\n", packet.seq_num);
// //         if (sendto(sockfd, &packet, sizeof(packet), 0, (struct sockaddr*)receiver_addr, addr_len) < 0) {
// //             perror("Sendto failed");
// //             exit(EXIT_FAILURE);
// //         }
// //     }

// //     // Now wait for acknowledgments
// //     for (int i = 0; i < total_chunks; i++) {
// //         int attempts = 0;  // Track number of attempts for each chunk
// //         int ack_received = 0; // Flag to track if ACK was received

// //         while (!ack_received ) { // Retry 5 times before giving up
// //             // Waiting for acknowledgment
// //             ssize_t ack_size = recvfrom(sockfd, &ack, sizeof(ack), 0, (struct sockaddr*)receiver_addr, &addr_len);
// //             if (ack_size > 0) {
// //                 if (ack.seq_num == i) {
// //                     printf("Received ACK for chunk %d\n", ack.seq_num);
// //                     ack_received = 1; // ACK received, stop resending
// //                 } else {
// //                     printf("Received incorrect ACK for chunk %d, expected %d\n", ack.seq_num, i);
// //                 }
// //             } else {
// //                 printf("Timeout waiting for ACK for chunk %d, resending...\n", i);
// //                 attempts++;
// //                 // Resend the chunk
// //                 printf("Resending chunk %d\n", i);
// //                 if (sendto(sockfd, &packet, sizeof(packet), 0, (struct sockaddr*)receiver_addr, addr_len) < 0) {
// //                     perror("Sendto failed");
// //                     exit(EXIT_FAILURE);
// //                 }
// //             }
// //         }

// //         // If after 5 attempts, the ACK is not received, break the loop (optional)
// //         if (!ack_received) {
// //             printf("Failed to receive ACK for chunk %d after 5 attempts. Giving up.\n", i);
// //             break;
// //         }
// //     }
// // }

// // int main() {
// //     int sockfd = create_socket();

// //     struct sockaddr_in receiver_addr;
// //     receiver_addr.sin_family = AF_INET;
// //     receiver_addr.sin_port = htons(8080); // Port number
// //     receiver_addr.sin_addr.s_addr = inet_addr("127.0.0.1"); // Receiver's address

// //     // Take input from the user
// //     char message[MAX_MESSAGE_SIZE];
// //     printf("Enter the message to send: ");
// //     fgets(message, MAX_MESSAGE_SIZE, stdin);  // Get the input from user

// //     int message_len = strlen(message);

// //     configure_timeout(sockfd); // Configure timeout for retransmission
// //     send_chunks(sockfd, &receiver_addr, message, message_len);

// //     close(sockfd);
// //     return 0;
// // }

// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include <unistd.h>
// #include <arpa/inet.h>
// #include <sys/time.h>

// #define CHUNK_SIZE 5
// #define TIMEOUT_SEC 0
// #define TIMEOUT_USEC 100000 // 0.1 seconds timeout
// #define MAX_MESSAGE_SIZE 1024 // Maximum size for user input message
// #define MAX_RETRIES 5 // Maximum number of retries for each chunk


//     char *red = "\033[0;31m";
//     char *green = "\033[0;32m";
//     char *yellow = "\033[0;33m";
//     char *blue = "\033[0;34m";
//     char *magenta = "\033[0;35m";
//     char *cyan = "\033[0;36m";
//     char *reset = "\033[0m";
// // Structure to represent each data chunk
// struct DataPacket {
//     int seq_num;    // Sequence number of the chunk
//     int total_chunks;  // Total number of chunks
//     char data[CHUNK_SIZE]; // Data chunk
// };

// // Structure to represent the acknowledgment
// struct AckPacket {
//     int seq_num; // Sequence number of the acknowledged chunk
// };

// // Function to create a socket
// int create_socket() {
//     int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
//     if (sockfd < 0) {
//         perror("Socket creation failed");
//         exit(EXIT_FAILURE);
//     }
//     return sockfd;
// }

// // Function to configure socket timeout for retransmission
// void configure_timeout(int sockfd) {
//     struct timeval timeout;
//     timeout.tv_sec = TIMEOUT_SEC;
//     timeout.tv_usec = TIMEOUT_USEC;
//     if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
//         perror("Setting socket timeout failed");
//         exit(EXIT_FAILURE);
//     }
// }

// // Function to send chunks with retransmission logic
// void send_chunks(int sockfd, struct sockaddr_in *receiver_addr, char *message, int msg_len) {
//     int total_chunks = (msg_len + CHUNK_SIZE - 1) / CHUNK_SIZE; // Calculate total number of chunks
//     printf("%sTotal no. of chuncks to be sent = %d%s\n",magenta,total_chunks,reset);
//     struct DataPacket packet;
//     struct AckPacket ack;
//     socklen_t addr_len = sizeof(*receiver_addr);

//     for (int i = 0; i < total_chunks; i++) {
//         packet.seq_num = i;
//         packet.total_chunks = total_chunks;
//         // memcpy(packet.data, message + i * CHUNK_SIZE, 
//         //        (i == total_chunks - 1) ? (msg_len % CHUNK_SIZE) : CHUNK_SIZE);
//         memcpy(packet.data, message + i * CHUNK_SIZE, CHUNK_SIZE);
//         int retries = 0;
//         int ack_received = 0;

//         while (!ack_received) {  // till we gt ack , 
//             // Skip sending every 3rd chunk for testing purposes
//             // if ((i + 1) % 3 != 0 || retries > 0) {
//             //     printf("Sending chunk %d (Attempt %d)\n", packet.seq_num, retries + 1);
//             //     if (sendto(sockfd, &packet, sizeof(packet), 0, (struct sockaddr*)receiver_addr, addr_len) < 0) {
//             //         perror("Sendto failed");
//             //         exit(EXIT_FAILURE);
//             //     }
//             // } else {
//             //     printf("Skipping initial send of chunk %d for testing\n", packet.seq_num);
//             // }
//              printf("Sending chunk %d (Attempt %d) with data %s%s%s\n", packet.seq_num, retries + 1,yellow,packet.data,reset);
//                 if (sendto(sockfd, &packet, sizeof(packet), 0, (struct sockaddr*)receiver_addr, addr_len) < 0) {
//                     perror("Sendto failed");
//                     exit(EXIT_FAILURE);
//                 }

//             // Wait for acknowledgment
//             ssize_t ack_size = recvfrom(sockfd, &ack, sizeof(ack), 0, (struct sockaddr*)receiver_addr, &addr_len);
//             if (ack_size > 0 && ack.seq_num == i) {
//                 printf("%sReceived ACK for chunk %d%s\n",green, ack.seq_num,reset);
//                 ack_received = 1;
//             } else {
//                 printf("%sTimeout or incorrect ACK for chunk %d%s\n",red, i,reset);
//                 retries++;
//             }
//         }

//         if (!ack_received) {
//             printf("Failed to receive ACK for chunk %d after %d attempts. Giving up.\n", i, MAX_RETRIES);
//             // You might want to handle this failure case (e.g., abort the transfer)
//         }
//     }
// }

// int main() {
//     int sockfd = create_socket();

//     struct sockaddr_in receiver_addr;
//     receiver_addr.sin_family = AF_INET;
//     receiver_addr.sin_port = htons(8083); // Port number
//     receiver_addr.sin_addr.s_addr = inet_addr("127.0.0.1"); // Receiver's address

//     // Take input from the user
//     char message[MAX_MESSAGE_SIZE];
//     printf("Enter the message to send: ");
//     fgets(message, MAX_MESSAGE_SIZE, stdin);
//     message[strcspn(message, "\n")] = 0; // Remove trailing newline

//     int message_len = strlen(message);

//     configure_timeout(sockfd); // Configure timeout for retransmission
//     send_chunks(sockfd, &receiver_addr, message, message_len);

//     close(sockfd);
//     return 0;
// }
// // #include <stdio.h>
// // #include <stdlib.h>
// // #include <string.h>
// // #include <unistd.h>
// // #include <arpa/inet.h>

// // #define CHUNK_SIZE 5
// // #define TIMEOUT_SEC 0
// // #define TIMEOUT_USEC 100000 // 0.1 seconds timeout
// // #define MAX_MESSAGE_SIZE 1024 // Maximum size for user input message

// // // Structure to represent each data chunk
// // struct DataPacket {
// //     int seq_num;    // Sequence number of the chunk
// //     int total_chunks;  // Total number of chunks
// //     char data[CHUNK_SIZE]; // Data chunk
// // };

// // // Structure to represent the acknowledgment
// // struct AckPacket {
// //     int seq_num; // Sequence number of the acknowledged chunk
// // };

// // // Function to create a socket
// // int create_socket() {
// //     int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
// //     if (sockfd < 0) {
// //         perror("Socket creation failed");
// //         exit(EXIT_FAILURE);
// //     }
// //     return sockfd;
// // }

// // // Function to configure socket timeout for retransmission
// // void configure_timeout(int sockfd) {
// //     struct timeval timeout;
// //     timeout.tv_sec = TIMEOUT_SEC;
// //     timeout.tv_usec = TIMEOUT_USEC;
// //     if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
// //         perror("Setting socket timeout failed");
// //         exit(EXIT_FAILURE);
// //     }
// // }

// // // Function to send chunks with retransmission logic
// // void send_chunks(int sockfd, struct sockaddr_in *receiver_addr, char *message, int msg_len) {
// //     int total_chunks = (msg_len + CHUNK_SIZE - 1) / CHUNK_SIZE; // Calculate total number of chunks
// //     struct DataPacket packet;
// //     struct AckPacket ack;
// //     socklen_t addr_len = sizeof(*receiver_addr);

// //     for (int i = 0; i < total_chunks; i++) {
// //         packet.seq_num = i;
// //         packet.total_chunks = total_chunks;
// //         memcpy(packet.data, message + i * CHUNK_SIZE, CHUNK_SIZE); // Copy the chunk

// //         // Send the chunk without waiting for ACK for the previous chunk
// //         printf("Sending chunk %d\n", packet.seq_num);
// //         if (sendto(sockfd, &packet, sizeof(packet), 0, (struct sockaddr*)receiver_addr, addr_len) < 0) {
// //             perror("Sendto failed");
// //             exit(EXIT_FAILURE);
// //         }
// //     }

// //     // Now wait for acknowledgments
// //     for (int i = 0; i < total_chunks; i++) {
// //         int attempts = 0;  // Track number of attempts for each chunk
// //         int ack_received = 0; // Flag to track if ACK was received

// //         while (!ack_received ) { // Retry 5 times before giving up
// //             // Waiting for acknowledgment
// //             ssize_t ack_size = recvfrom(sockfd, &ack, sizeof(ack), 0, (struct sockaddr*)receiver_addr, &addr_len);
// //             if (ack_size > 0) {
// //                 if (ack.seq_num == i) {
// //                     printf("Received ACK for chunk %d\n", ack.seq_num);
// //                     ack_received = 1; // ACK received, stop resending
// //                 } else {
// //                     printf("Received incorrect ACK for chunk %d, expected %d\n", ack.seq_num, i);
// //                 }
// //             } else {
// //                 printf("Timeout waiting for ACK for chunk %d, resending...\n", i);
// //                 attempts++;
// //                 // Resend the chunk
// //                 printf("Resending chunk %d\n", i);
// //                 if (sendto(sockfd, &packet, sizeof(packet), 0, (struct sockaddr*)receiver_addr, addr_len) < 0) {
// //                     perror("Sendto failed");
// //                     exit(EXIT_FAILURE);
// //                 }
// //             }
// //         }

// //         // If after 5 attempts, the ACK is not received, break the loop (optional)
// //         if (!ack_received) {
// //             printf("Failed to receive ACK for chunk %d after 5 attempts. Giving up.\n", i);
// //             break;
// //         }
// //     }
// // }

// // int main() {
// //     int sockfd = create_socket();

// //     struct sockaddr_in receiver_addr;
// //     receiver_addr.sin_family = AF_INET;
// //     receiver_addr.sin_port = htons(8080); // Port number
// //     receiver_addr.sin_addr.s_addr = inet_addr("127.0.0.1"); // Receiver's address

// //     // Take input from the user
// //     char message[MAX_MESSAGE_SIZE];
// //     printf("Enter the message to send: ");
// //     fgets(message, MAX_MESSAGE_SIZE, stdin);  // Get the input from user

// //     int message_len = strlen(message);

// //     configure_timeout(sockfd); // Configure timeout for retransmission
// //     send_chunks(sockfd, &receiver_addr, message, message_len);

// //     close(sockfd);
// //     return 0;
// // }



// // #include <stdio.h>
// // #include <stdlib.h>
// // #include <string.h>
// // #include <unistd.h>
// // #include <arpa/inet.h>

// // #define CHUNK_SIZE 5
// // #define TIMEOUT_SEC 0
// // #define TIMEOUT_USEC 200000 // Increased timeout to 0.2 seconds for better timeout handling
// // #define MAX_MESSAGE_SIZE 1024 // Maximum size for user input message

// // // Structure to represent each data chunk
// // struct DataPacket {
// //     int seq_num;    // Sequence number of the chunk
// //     int total_chunks;  // Total number of chunks
// //     char data[CHUNK_SIZE]; // Data chunk
// // };

// // // Structure to represent the acknowledgment
// // struct AckPacket {
// //     int seq_num; // Sequence number of the acknowledged chunk
// // };

// // // Function to create a socket
// // int create_socket() {
// //     int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
// //     if (sockfd < 0) {
// //         perror("Socket creation failed");
// //         exit(EXIT_FAILURE);
// //     }
// //     return sockfd;
// // }

// // // Function to configure socket timeout for retransmission
// // void configure_timeout(int sockfd) {
// //     struct timeval timeout;
// //     timeout.tv_sec = TIMEOUT_SEC;
// //     timeout.tv_usec = TIMEOUT_USEC;
// //     if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
// //         perror("Setting socket timeout failed");
// //         exit(EXIT_FAILURE);
// //     }
// // }

// // // Function to send chunks with retransmission logic
// // void send_chunks(int sockfd, struct sockaddr_in *receiver_addr, char *message, int msg_len) {
// //     int total_chunks = (msg_len + CHUNK_SIZE - 1) / CHUNK_SIZE; // Calculate total number of chunks
// //     struct DataPacket packet;
// //     struct AckPacket ack;
// //     socklen_t addr_len = sizeof(*receiver_addr);

// //     for (int i = 0; i < total_chunks; i++) {
// //         packet.seq_num = i;
// //         packet.total_chunks = total_chunks;
// //         memcpy(packet.data, message + i * CHUNK_SIZE, CHUNK_SIZE); // Copy the chunk

// //         int attempts = 0;  // Track number of attempts for each chunk
// //         int ack_received = 0; // Flag to track if ACK was received

// //         // Resend if ACK is not received within timeout
// //         while (!ack_received && attempts < 5) { // Retry 5 times before giving up
// //             printf("Sending chunk %d (Attempt %d)\n", packet.seq_num, attempts + 1);
// //             if (sendto(sockfd, &packet, sizeof(packet), 0, (struct sockaddr*)receiver_addr, addr_len) < 0) {
// //                 perror("Sendto failed");
// //                 exit(EXIT_FAILURE);
// //             }

// //             // Waiting for acknowledgment
// //             ssize_t ack_size = recvfrom(sockfd, &ack, sizeof(ack), 0, (struct sockaddr*)receiver_addr, &addr_len);
// //             if (ack_size > 0) {
// //                 if (ack.seq_num == packet.seq_num) {
// //                     printf("Received ACK for chunk %d\n", ack.seq_num);
// //                     ack_received = 1; // ACK received, stop resending
// //                     break;
// //                 } else {
// //                     printf("Received incorrect ACK for chunk %d, expected %d\n", ack.seq_num, packet.seq_num);
// //                 }
// //             } else {
// //                 printf("Timeout, resending chunk %d\n", packet.seq_num);
// //                 attempts++;
// //             }
// //         }

// //         // If after 5 attempts, the ACK is not received, break the loop (optional, depending on failure policy)
// //         if (!ack_received) {
// //             printf("Failed to receive ACK for chunk %d after 5 attempts. Giving up.\n", packet.seq_num);
// //             break;
// //         }
// //     }
// // }

// // int main() {
// //     int sockfd = create_socket();

// //     struct sockaddr_in receiver_addr;
// //     receiver_addr.sin_family = AF_INET;
// //     receiver_addr.sin_port = htons(8080); // Port number
// //     receiver_addr.sin_addr.s_addr = inet_addr("127.0.0.1"); // Receiver's address

// //     // Take input from the user
// //     char message[MAX_MESSAGE_SIZE];
// //     printf("Enter the message to send: ");
// //     fgets(message, MAX_MESSAGE_SIZE, stdin);  // Get the input from user

// //     int message_len = strlen(message);

// //     configure_timeout(sockfd); // Configure timeout for retransmission
// //     send_chunks(sockfd, &receiver_addr, message, message_len);

// //     close(sockfd);
// //     return 0;
// // }
