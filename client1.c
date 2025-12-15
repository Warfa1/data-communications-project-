#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <stdint.h>

#define SERVER_PORT 8080
#define BUFFER_SIZE 4096

//------------------------------------------
// PARITY BIT
//------------------------------------------
int parity_bit(const char *text) {
    int count = 0;
    for(int i=0;text[i];i++)
        for(int b=0;b<8;b++)
            if(text[i] & (1<<b)) count++;
    return count % 2;
}

//------------------------------------------
// 2D PARITY (8x8 matrix)
//------------------------------------------
void parity_2d(const char *text, char *output) {
    int matrix[8][8] = {0};
    int rowParity[8]={0}, colParity[8]={0};
    int idx = 0;

    for(int r=0;r<8 && text[idx];r++){
        unsigned char c = text[idx++];
        for(int b=0;b<8;b++)
            matrix[r][b] = (c>>b)&1;
    }

    for(int r=0;r<8;r++){
        int sum=0;
        for(int c=0;c<8;c++) sum+=matrix[r][c];
        rowParity[r]=sum%2;
    }

    for(int c=0;c<8;c++){
        int sum=0;
        for(int r=0;r<8;r++) sum+=matrix[r][c];
        colParity[c]=sum%2;
    }

    sprintf(output,
        "R:%d%d%d%d%d%d%d%d C:%d%d%d%d%d%d%d%d",
        rowParity[0],rowParity[1],rowParity[2],rowParity[3],
        rowParity[4],rowParity[5],rowParity[6],rowParity[7],
        colParity[0],colParity[1],colParity[2],colParity[3],
        colParity[4],colParity[5],colParity[6],colParity[7]
    );
}

//------------------------------------------
// CRC16
//------------------------------------------
unsigned short crc16(const unsigned char *data, int len){
    unsigned short crc = 0xFFFF;
    for(int i=0;i<len;i++){
        crc ^= data[i];
        for(int j=0;j<8;j++)
            crc = (crc & 1) ? (crc>>1)^0xA001 : crc>>1;
    }
    return crc;
}

//------------------------------------------
// CHECKSUM (Internet checksum)
//------------------------------------------
unsigned short checksum16(const unsigned char *data, int len){
    uint32_t sum = 0;

    for(int i=0;i<len-1;i+=2)
        sum += (data[i]<<8) + data[i+1];

    if(len%2==1)
        sum += data[len-1]<<8;

    while(sum>>16)
        sum = (sum & 0xFFFF) + (sum>>16);

    return ~sum;
}

//------------------------------------------
// HAMMING CODE 8→12 bits
//------------------------------------------
void hamming_encode(char c, char *out) {
    int d[8];
    for(int i=0;i<8;i++) d[i]=(c>>i)&1;

    int h[13];

    h[3]=d[0];
    h[5]=d[1];
    h[6]=d[2];
    h[7]=d[3];
    h[9]=d[4];
    h[10]=d[5];
    h[11]=d[6];
    h[12]=d[7];

    h[1]=h[3]^h[5]^h[7]^h[9]^h[11];
    h[2]=h[3]^h[6]^h[7]^h[10]^h[11];
    h[4]=h[5]^h[6]^h[7]^h[12];
    h[8]=h[9]^h[10]^h[11]^h[12];

    for(int i=1;i<=12;i++) out[i-1]=h[i]+'0';
    out[12]='\0';
}

//------------------------------------------
// MAIN — CLIENT 1
//------------------------------------------

      int main() {

    while(1) {
        char message[BUFFER_SIZE];
        int choice;

        printf("\nEnter message (or type EXIT to quit): ");
        fgets(message, sizeof(message), stdin);
        message[strcspn(message, "\n")] = 0;

        if(strcmp(message, "EXIT") == 0)
            break;

        printf("Select method:\n");
        printf("1. Parity\n");
        printf("2. CRC16\n");
        printf("3. 2D Parity\n");
        printf("4. Hamming\n");
        printf("5. Checksum\n");
        printf("Enter choice: ");
        scanf("%d", &choice);
        getchar(); // remove leftover newline

        char control[4096] = "";
        char packet[4096] = "";

        // SAME LOGIC YOU ALREADY HAVE:
        if(choice == 1) {
            sprintf(control, "%d", parity_bit(message));
            sprintf(packet, "%s|Parity|%s", message, control);

        } else if(choice == 2) {
            sprintf(control,"%04X", crc16((unsigned char*)message, strlen(message)));
            sprintf(packet, "%s|CRC16|%s", message, control);

        } else if(choice == 3) {
            parity_2d(message, control);
            sprintf(packet, "%s|2D|%s", message, control);

        } else if(choice == 4) {
            char temp[20];
            for(int i=0; message[i]; i++){
                hamming_encode(message[i], temp);
                strcat(control, temp);
            }
            sprintf(packet, "%s|Hamming|%s", message, control);

        } else if(choice == 5) {
            sprintf(control,"%04X", checksum16((unsigned char*)message, strlen(message)));
            sprintf(packet,"%s|Checksum|%s", message, control);

        } else {
            printf("Invalid choice\n");
            continue; // <---- IMPORTANT
        }

        // Send the packet
        int sock = socket(AF_INET, SOCK_STREAM, 0);
        struct sockaddr_in serv;
        serv.sin_family = AF_INET;
        serv.sin_port = htons(SERVER_PORT);
        inet_pton(AF_INET, "127.0.0.1", &serv.sin_addr);

        if(connect(sock, (struct sockaddr*)&serv, sizeof(serv)) < 0) {
            printf("Server not found.\n");
            close(sock);
            continue;
        }

        send(sock, packet, strlen(packet), 0);
        printf("Sent: %s\n", packet);

        close(sock);
    }

    return 0;
}
