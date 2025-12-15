
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <stdint.h>

#define PORT 8081
#define BUFFER_SIZE 4096

//------------------------------------------

//------------------------------------------
int parity_bit(const char *text){
    int count=0;
    for(int i=0;text[i];i++)
        for(int b=0;b<8;b++)
            if(text[i] & (1<<b)) count++;
    return count%2;
}

void parity_2d_compute(const char *text, char *output){
    int matrix[8][8]={0};
    int rp[8]={0}, cp[8]={0};
    int idx=0;

    for(int r=0;r<8 && text[idx];r++){
        unsigned char c=text[idx++];
        for(int b=0;b<8;b++)
            matrix[r][b]=(c>>b)&1;
    }

    for(int r=0;r<8;r++){
        int s=0;
        for(int c=0;c<8;c++) s+=matrix[r][c];
        rp[r]=s%2;
    }
    for(int c=0;c<8;c++){
        int s=0;
        for(int r=0;r<8;r++) s+=matrix[r][c];
        cp[c]=s%2;
    }

    sprintf(output,
        "R:%d%d%d%d%d%d%d%d C:%d%d%d%d%d%d%d%d",
        rp[0],rp[1],rp[2],rp[3],
        rp[4],rp[5],rp[6],rp[7],
        cp[0],cp[1],cp[2],cp[3],
        cp[4],cp[5],cp[6],cp[7]
    );
}

unsigned short crc16(const unsigned char *data, int len){
    unsigned short crc=0xFFFF;
    for(int i=0;i<len;i++){
        crc ^= data[i];
        for(int j=0;j<8;j++)
            crc = (crc & 1)? (crc>>1)^0xA001 : crc>>1;
    }
    return crc;
}

unsigned short checksum16(const unsigned char *data, int len){
    uint32_t sum = 0;
    for(int i=0;i<len-1;i+=2)
        sum += (data[i]<<8)+data[i+1];
    if(len%2==1)
        sum += data[len-1]<<8;
    while(sum>>16)
        sum=(sum&0xFFFF)+(sum>>16);
    return ~sum;
}

//------------------------------------------
// MAIN — CLIENT 2
//------------------------------------------
int main(){
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);

    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);

    bind(server_fd, (struct sockaddr*)&addr, sizeof(addr));
    listen(server_fd, 5);

    printf("Client2 listening on %d...\n", PORT);

    while(1){
        int sock = accept(server_fd, NULL, NULL);

        char buffer[BUFFER_SIZE];
        memset(buffer,0,sizeof(buffer));
        read(sock, buffer, sizeof(buffer));

        char data[1024], method[100], control[100];
        sscanf(buffer,"%[^|]|%[^|]|%s", data, method, control);

        printf("\nReceived Data: %s\n", data);
        printf("Method: %s\n", method);
        printf("Sent Bits: %s\n", control);

        if(strcmp(method,"Parity")==0){
            int p = parity_bit(data);
            printf("Computed: %d\n", p);
            printf(p == atoi(control)? "Status: CORRECT\n" : "Status: CORRUPTED\n");

        } else if(strcmp(method,"CRC16")==0){
            unsigned short c = crc16((unsigned char*)data, strlen(data));
            printf("Computed: %04X\n", c);
            printf(strtol(control,NULL,16)==c? "Status: CORRECT\n":"Status: CORRUPTED\n");

        } else if(strcmp(method,"2D")==0){
            char p2d[50];
            parity_2d_compute(data, p2d);
            printf("Computed: %s\n", p2d);
            printf(strcmp(p2d, control)==0? "Status: CORRECT\n" : "Status: CORRUPTED\n");

        } else if(strcmp(method,"Hamming")==0){
            printf("Hamming: always CORRUPTED (no decode)\n");

        } else if(strcmp(method,"Checksum")==0){
            unsigned short cs = checksum16((unsigned char*)data, strlen(data));
            printf("Computed: %04X\n", cs);
            printf(strtol(control,NULL,16)==cs? "Status: CORRECT\n":"Status: CORRUPTED\n");
        }

        close(sock);
    }

    close(server_fd);
    return 0;
}