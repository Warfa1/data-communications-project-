
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <time.h>

#define PORT 8080
#define BUFFER_SIZE 4096

// Random bit flip
void corrupt_data(char *data) {
    int len = strlen(data);
    if(len == 0) return;

    int idx = rand() % len;
    int bit = rand() % 8;

    data[idx] ^= (1 << bit);
}

int main() {
    srand(time(NULL));

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);

    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);

    bind(server_fd, (struct sockaddr*)&addr, sizeof(addr));
    listen(server_fd, 5);
    printf("Server listening on port %d...\n", PORT);

    while(1){
        int client_sock = accept(server_fd, NULL, NULL);

        char buffer[BUFFER_SIZE];
        memset(buffer,0,sizeof(buffer));
        read(client_sock, buffer, sizeof(buffer));

        printf("Received: %s\n", buffer);

        char data[1024], method[100], control[100];
        sscanf(buffer,"%[^|]|%[^|]|%s", data, method, control);

        corrupt_data(data);

        printf("Corrupted data: %s\n", data);

        int sock2 = socket(AF_INET, SOCK_STREAM, 0);
        struct sockaddr_in c2;
        c2.sin_family = AF_INET;
        c2.sin_port = htons(8081);
        inet_pton(AF_INET, "127.0.0.1", &c2.sin_addr);

        while(connect(sock2, (struct sockaddr*)&c2, sizeof(c2))<0){
            usleep(100000);
        }

        char newpacket[BUFFER_SIZE];
        sprintf(newpacket,"%s|%s|%s", data, method, control);

        send(sock2, newpacket, strlen(newpacket), 0);

        close(sock2);
        close(client_sock);
    }

    close(server_fd);
    return 0;
}