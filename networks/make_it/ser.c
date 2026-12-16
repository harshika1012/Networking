#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/time.h>
#include <fcntl.h>
#include <errno.h>

#define CHUNK_SIZE 5
#define TIMEOUT_SEC 0
#define TIMEOUT_USEC 100000   // 0.1 seconds timeout
#define MAX_MESSAGE_SIZE 1024 // Maximum size for user input message
#define MAX_RETRIES 5         // Maximum number of retries for each chunk
#define MAX_CHUNKS (MAX_MESSAGE_SIZE / CHUNK_SIZE)
#define WINDOW_SIZE 6

char *red = "\033[0;31m";
char *green = "\033[0;32m";
char *yellow = "\033[0;33m";
char *blue = "\033[0;34m";
char *magenta = "\033[0;35m";
char *cyan = "\033[0;36m";
char *reset = "\033[0m";
// Structure to represent each data chunk
struct DataPacket
{
    int seq_num;           // Sequence number of the chunk
    int total_chunks;      // Total number of chunks
    char data[CHUNK_SIZE]; // Data chunk
};

// Structure to represent the acknowledgment
struct AckPacket
{
    int seq_num; // Sequence number of the acknowledged chunk
};

// Function to create a socket
int create_socket()
{
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0)
    {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }
    return sockfd;
}
void set_socket_nonblocking(int sockfd)
{
    int flags = fcntl(sockfd, F_GETFL, 0);
    if (flags == -1)
    {
        perror("fcntl F_GETFL");
        exit(EXIT_FAILURE);
    }
    if (fcntl(sockfd, F_SETFL, flags | O_NONBLOCK) == -1)
    {
        perror("fcntl F_SETFL O_NONBLOCK");
        exit(EXIT_FAILURE);
    }
}

void send_chunk(int sockfd, struct sockaddr_in *receiver_addr, struct DataPacket *packet)
{
    socklen_t addr_len = sizeof(*receiver_addr);
    if (sendto(sockfd, packet, sizeof(*packet), 0, (struct sockaddr *)receiver_addr, addr_len) < 0)
    {
        if (errno != EAGAIN && errno != EWOULDBLOCK)
        {
            perror("Sendto failed");
            exit(EXIT_FAILURE);
        }
    }
    else
    {
        printf("Sent chunk %d with data %s%s%s\n", packet->seq_num, yellow, packet->data, reset);
    }
}

int receive_ack(int sockfd, struct sockaddr_in *receiver_addr, struct AckPacket *ack)
{
    socklen_t addr_len = sizeof(*receiver_addr);
    ssize_t ack_size = recvfrom(sockfd, ack, sizeof(*ack), 0, (struct sockaddr *)receiver_addr, &addr_len);
    if (ack_size > 0)
    {
        printf("%sReceived ACK for chunk %d%s\n", green, ack->seq_num, reset);
        return 1;
    }
    else if (errno != EAGAIN && errno != EWOULDBLOCK)
    {
        perror("recvfrom failed");
    }
    return 0;
}

void send_chunks(int sockfd, struct sockaddr_in *receiver_addr, char *message, int msg_len)
{
    int total_chunks = (msg_len + CHUNK_SIZE - 1) / CHUNK_SIZE;
    printf("%sTotal number of chunks to be sent = %d%s\n", magenta, total_chunks, reset);

    struct DataPacket packets[MAX_CHUNKS];
    int acked[MAX_CHUNKS] = {0};
    int base = 0;
    int next_seq_num = 0;

    // Prepare all packets
    for (int i = 0; i < total_chunks; i++)
    {
        packets[i].seq_num = i;
        packets[i].total_chunks = total_chunks;
        memcpy(packets[i].data, message + i * CHUNK_SIZE, CHUNK_SIZE);
    }

    struct timeval last_transmission_time;
    gettimeofday(&last_transmission_time, NULL);

    while (base < total_chunks)
    {
        // Send packets in the window
        while (next_seq_num < base + WINDOW_SIZE && next_seq_num < total_chunks)
        {
            if (!acked[next_seq_num])
            {
                send_chunk(sockfd, receiver_addr, &packets[next_seq_num]);
                gettimeofday(&last_transmission_time, NULL);
            }
            next_seq_num++;
        }

        // Check for ACKs
        struct AckPacket ack;
        while (receive_ack(sockfd, receiver_addr, &ack))
        {
            if (ack.seq_num >= base && ack.seq_num < next_seq_num)
            {
                acked[ack.seq_num] = 1;
                while (base < total_chunks && acked[base])
                {
                    base++;
                }
            }
        }

        // Check for timeout
        struct timeval current_time;
        gettimeofday(&current_time, NULL);
        if ((current_time.tv_sec - last_transmission_time.tv_sec) * 1000000 +
                (current_time.tv_usec - last_transmission_time.tv_usec) >
            TIMEOUT_USEC)
        {
            printf("%sTimeout occurred. Resending unacked packets.%s\n", red, reset);
            next_seq_num = base;
        }

        usleep(1000); // Small delay to prevent busy-waiting
    }

    printf("%sAll chunks sent and acknowledged.%s\n", green, reset);
}

void configure_timeout(int sockfd, int enable)
{
    struct timeval timeout;
    if (enable)
    {
        timeout.tv_sec = TIMEOUT_SEC;
        timeout.tv_usec = TIMEOUT_USEC;
    }
    else
    {
        timeout.tv_sec = 0;
        timeout.tv_usec = 0;
    }

    if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0)
    {
        perror("Setting socket timeout failed");
        exit(EXIT_FAILURE);
    }
}

// Function to send chunks with retransmission logic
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
void receive_chunks(int sockfd, struct sockaddr_in *sender_addr)
{
    struct DataPacket packet;
    struct AckPacket ack;
    socklen_t addr_len = sizeof(*sender_addr);

    char message[1024] = {0};
    int received_chunks = 0;
    int total_chunks = -1;
    int proper_count = 0;
    while (1)
    {
        ssize_t packet_size = recvfrom(sockfd, &packet, sizeof(packet), 0, (struct sockaddr *)sender_addr, &addr_len);
        if (packet_size > 0)
        {
            // First time receiving the total chunk number
            if (total_chunks == -1)
            {
                total_chunks = packet.total_chunks;
                printf("Expecting %d chunks in total\n", total_chunks);
            }

            printf("%sReceived chunk %d%s %s%s%s\n", green, packet.seq_num, reset, blue, packet.data, reset);
            // memcpy(message + packet.seq_num * CHUNK_SIZE, packet.data,
            //        (packet.seq_num == total_chunks - 1) ? (strlen(packet.data) % CHUNK_SIZE) : CHUNK_SIZE);
            memcpy(message + packet.seq_num * CHUNK_SIZE, packet.data, CHUNK_SIZE);
            // Send ACK for the received chunk (skip every third ACK for testing)
            // if (received_chunks % 3 !=0) {  // Skip every third ACK
            ack.seq_num = packet.seq_num;
            proper_count++;
            printf("Sending ACK for chunk %d\n", ack.seq_num);
            if (sendto(sockfd, &ack, sizeof(ack), 0, (struct sockaddr *)sender_addr, addr_len) < 0)
            {
                perror("Failed to send ACK");
                // }
                //} else {
                // printf("%sSkipping ACK for chunk %d%s\n",red, packet.seq_num,reset); // For debugging
                //}

                received_chunks++;

                // If all chunks are received, break out of the loop
                if (proper_count == total_chunks)
                {
                    break;
                }
            }
            else
            {
                perror("Failed to receive data");
            }
        }

        printf("All chunks received. Message: %s%s%s\n", yellow, message, reset);
    }
}
    int main()
    {
        int sockfd = create_socket();
        // set_socket_nonblocking(sockfd);
        struct sockaddr_in sender_addr;
        sender_addr.sin_family = AF_INET;
        sender_addr.sin_port = htons(8081); // Same port number
        sender_addr.sin_addr.s_addr = INADDR_ANY;
        // Receiver's address

        if (bind(sockfd, (struct sockaddr *)&sender_addr, sizeof(sender_addr)) < 0)
        {
            perror("Bind failed");
            exit(EXIT_FAILURE);
        }
        else
        {
            printf("Server is listening on port 8083\n"); // Add this line to confirm server is bound and ready
        }
        // Take input from the user
        int toggle = 0;
        while (1)
        {
            if (toggle == 1)
            {
                configure_timeout(sockfd, 0);
                printf("%s==========Sending==========%s\n", yellow, reset);
                char message[MAX_MESSAGE_SIZE];
                printf("Enter the message to send: ");
                fgets(message, MAX_MESSAGE_SIZE, stdin);
                message[strcspn(message, "\n")] = 0; // Remove trailing newline

                int message_len = strlen(message);

                configure_timeout(sockfd, 1); // Configure timeout for retransmission
                send_chunks(sockfd, &sender_addr, message, message_len);
                printf("Total data sent\n");
                toggle = 0;
            }
            else if (toggle == 0)
            {
                configure_timeout(sockfd, 0);
                printf("%s==========Listening==========%s\n", yellow, reset);
                receive_chunks(sockfd, &sender_addr);
                toggle = 1;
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
    // void receive_chunks(int sockfd, struct sockaddr_in *sender_addr) {
    //     struct DataPacket packet;
    //     struct AckPacket ack;
    //     socklen_t addr_len = sizeof(*sender_addr);

    //     char message[1024] = {0};
    //     int received_chunks = 0;
    //     int total_chunks = -1;
    //     int proper_count = 0;
    //     while (1) {
    //         ssize_t packet_size = recvfrom(sockfd, &packet, sizeof(packet), 0, (struct sockaddr*)sender_addr, &addr_len);
    //         if (packet_size > 0) {
    //             // First time receiving the total chunk number
    //             if (total_chunks == -1) {
    //                 total_chunks = packet.total_chunks;
    //                 printf("Expecting %d chunks in total\n", total_chunks);
    //             }

    //             printf("%sReceived chunk %d%s %s%s%s\n",green, packet.seq_num,reset ,blue,packet.data,reset);
    //             // memcpy(message + packet.seq_num * CHUNK_SIZE, packet.data,
    //             //        (packet.seq_num == total_chunks - 1) ? (strlen(packet.data) % CHUNK_SIZE) : CHUNK_SIZE);
    //              memcpy(message + packet.seq_num * CHUNK_SIZE, packet.data, CHUNK_SIZE);
    //             // Send ACK for the received chunk (skip every third ACK for testing)
    //             if (received_chunks != 3) {  // Skip every third ACK
    //                 ack.seq_num = packet.seq_num;
    //                 proper_count++;
    //                 printf("Sending ACK for chunk %d\n", ack.seq_num);
    //                 if (sendto(sockfd, &ack, sizeof(ack), 0, (struct sockaddr*)sender_addr, addr_len) < 0) {
    //                     perror("Failed to send ACK");
    //                 }
    //             } else {
    //                 printf("%sSkipping ACK for chunk %d%s\n",red, packet.seq_num,reset); // For debugging
    //             }

    //             received_chunks++;

    //             // If all chunks are received, break out of the loop
    //             if (proper_count == total_chunks) {
    //                 break;
    //             }
    //         } else {
    //             perror("Failed to receive data");
    //         }
    //     }

    //     printf("All chunks received. Message: %s%s%s\n",yellow, message,reset);
    // }

    // int main() {
    //    int sockfd = create_socket();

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
    //         // if(toggle==1){
    //         //     configure_timeout(sockfd,0);
    //         //     printf("%s==========Sending==========%s\n",yellow,reset);
    //         //     char message[MAX_MESSAGE_SIZE];
    //         //     printf("Enter the message to send: ");
    //         //     fgets(message, MAX_MESSAGE_SIZE, stdin);
    //         //     message[strcspn(message, "\n")] = 0; // Remove trailing newline

    //         //     int message_len = strlen(message);

    //         //     configure_timeout(sockfd,1); // Configure timeout for retransmission
    //         //     send_chunks(sockfd, &sender_addr, message, message_len);
    //         //     printf("Total data sent\n");
    //         //     toggle=0;
    //         // }
    //         // else if(toggle==0){
    //             configure_timeout(sockfd,0);
    //             printf("%s==========Listening==========%s\n",yellow,reset);
    //             receive_chunks(sockfd,&sender_addr);
    //             toggle=1;
    //         // }
    //     }
    //     close(sockfd);
    //     return 0;
    // }
