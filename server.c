#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/select.h>

#define BUF_SIZE 1024
#define MAX_CLIENTS 10

typedef struct ProtocolStrategy {
    void (*sendMessage)(int sock, const char* msg);
    int (*receiveMessage)(int sock, char* buf);
} ProtocolStrategy;

void tcpSend(int sock, const char* msg) {
    write(sock, msg, strlen(msg));
}

int tcpReceive(int sock, char* buf) {
    return read(sock, buf, BUF_SIZE);
}

void udpSend(int sock, const char* msg) {
    struct sockaddr_in addr;
    socklen_t len = sizeof(addr);
    getpeername(sock, (struct sockaddr*)&addr, &len);
    sendto(sock, msg, strlen(msg), 0, (struct sockaddr*)&addr, len);
}

int udpReceive(int sock, char* buf) {
    struct sockaddr_in addr;
    socklen_t len = sizeof(addr);
    return recvfrom(sock, buf, BUF_SIZE, 0, (struct sockaddr*)&addr, &len);
}

ProtocolStrategy TCPStrategy = { tcpSend, tcpReceive };
ProtocolStrategy UDPStrategy = { udpSend, udpReceive };

typedef struct ChatClient {
    int sock;
    struct ChatClient* next;
} ChatClient;

typedef struct ChatServer {
    ChatClient* clients;
    ProtocolStrategy* strategy;
} ChatServer;

void attachClient(ChatServer* server, int sock) {
    ChatClient* client = (ChatClient*)malloc(sizeof(ChatClient));
    client->sock = sock;
    client->next = server->clients;
    server->clients = client;
}

void notifyClients(ChatServer* server, const char* msg) {
    ChatClient* current = server->clients;
    while (current) {
        server->strategy->sendMessage(current->sock, msg);
        current = current->next;
    }
}

int main() {
    int tcp_sock, udp_sock, client_sock;
    struct sockaddr_in tcp_addr, udp_addr, cli_addr;
    socklen_t cli_len = sizeof(cli_addr);
    fd_set readfds;
    char buf[BUF_SIZE];
    ChatServer server;
    server.clients = NULL;
    server.strategy = &TCPStrategy;

    tcp_sock = socket(AF_INET, SOCK_STREAM, 0);
    memset(&tcp_addr, 0, sizeof(tcp_addr));
    tcp_addr.sin_family = AF_INET;
    tcp_addr.sin_addr.s_addr = INADDR_ANY;
    tcp_addr.sin_port = htons(9000);
    bind(tcp_sock, (struct sockaddr*)&tcp_addr, sizeof(tcp_addr));
    listen(tcp_sock, 5);

    udp_sock = socket(AF_INET, SOCK_DGRAM, 0);
    memset(&udp_addr, 0, sizeof(udp_addr));
    udp_addr.sin_family = AF_INET;
    udp_addr.sin_addr.s_addr = INADDR_ANY;
    udp_addr.sin_port = htons(9001);
    bind(udp_sock, (struct sockaddr*)&udp_addr, sizeof(udp_addr));

    while (1) {
        FD_ZERO(&readfds);
        FD_SET(tcp_sock, &readfds);
        FD_SET(udp_sock, &readfds);
        int max_fd = tcp_sock > udp_sock ? tcp_sock : udp_sock;

        ChatClient* current = server.clients;
        while (current) {
            FD_SET(current->sock, &readfds);
            if (current->sock > max_fd) max_fd = current->sock;
            current = current->next;
        }

        select(max_fd + 1, &readfds, NULL, NULL, NULL);

        if (FD_ISSET(tcp_sock, &readfds)) {
            client_sock = accept(tcp_sock, (struct sockaddr*)&cli_addr, &cli_len);
            attachClient(&server, client_sock);
        }

        if (FD_ISSET(udp_sock, &readfds)) {
            int len = udpReceive(udp_sock, buf);
            buf[len] = '\0';
            notifyClients(&server, buf);
        }

        current = server.clients;
        while (current) {
            if (FD_ISSET(current->sock, &readfds)) {
                int len = tcpReceive(current->sock, buf);
                if (len <= 0) {
                    close(current->sock);
                } else {
                    buf[len] = '\0';
                    notifyClients(&server, buf);
                }
            }
            current = current->next;
        }
    }
}
