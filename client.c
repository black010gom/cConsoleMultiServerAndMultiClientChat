#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define BUF_SIZE 1024

int main() {
    int sock;
    struct sockaddr_in addr;
    char buf[BUF_SIZE];

    sock = socket(AF_INET, SOCK_STREAM, 0);
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    addr.sin_port = htons(9000);

    if (connect(sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        sock = socket(AF_INET, SOCK_DGRAM, 0);
        addr.sin_port = htons(9001);
    }

    while (1) {
        printf("메시지 입력: ");
        fgets(buf, BUF_SIZE, stdin);
        send(sock, buf, strlen(buf), 0);
        int len = recv(sock, buf, BUF_SIZE, 0);
        if (len > 0) {
            buf[len] = '\0';
            printf("서버 메시지: %s\n", buf);
        }
    }
}
