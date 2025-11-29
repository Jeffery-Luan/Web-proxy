#define _POSIX_C_SOURCE 200112L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>    
#include <sys/socket.h>     
#include <netdb.h>          
#include "proxy.h"


int create_listen_socket(char* port) {
    int sockfd, re = 1, s;
    struct addrinfo hints, *res, *p;

    

    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_INET6;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    s = getaddrinfo(NULL, port, &hints, &res);
    if (s != 0) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(s));
        exit(EXIT_FAILURE);
    }

    for (p = res; p != NULL; p = p->ai_next) {
        sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (sockfd < 0) continue;

        if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &re, sizeof(int)) < 0) {
            perror("setsockopt");
            exit(EXIT_FAILURE);
        }

        if (bind(sockfd, p->ai_addr, p->ai_addrlen) == 0) break;

        close(sockfd);
    }

    freeaddrinfo(res);

    if (p == NULL) {  // not bind successfully after loop
        fprintf(stderr, "Failed to bind socket\n");
        exit(EXIT_FAILURE);
    }

    if (listen(sockfd, 10) < 0) {
        perror("listen");
        exit(EXIT_FAILURE);
    }

    return sockfd;
}

int create_client_socket(char* host, char* port) {
    int sockfd, s;
    struct addrinfo hints, *servinfo, *rp;

    // Remove brackets if present
    char clean_host[256];
    if (host[0] == '[') {
        size_t len = strlen(host);
        if (host[len - 1] == ']') {
            strncpy(clean_host, host + 1, len - 2);
            clean_host[len - 2] = '\0';
            host = clean_host;
        }
    }

    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_INET6;
    hints.ai_socktype = SOCK_STREAM;

    s = getaddrinfo(host, port, &hints, &servinfo);
    if (s != 0) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(s));
        exit(EXIT_FAILURE);
    }

    for (rp = servinfo; rp != NULL; rp = rp->ai_next) {
        sockfd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (sockfd == -1) continue;
        if (connect(sockfd, rp->ai_addr, rp->ai_addrlen) != -1) break;
        close(sockfd);
    }

    if (rp == NULL) {
        fprintf(stderr, "client: failed to connect\n");
        exit(EXIT_FAILURE);
    }

    freeaddrinfo(servinfo);
    return sockfd;
}


int read_write_response(int serverfd, char* buffer, int clientfd) {
    int n, len = 0, res_len = 0;
    char ch;

    while ((n = read(serverfd, &ch, sizeof(ch))) > 0) {
        write(clientfd, &ch, sizeof(ch));
        res_len++;
        if (len < 100*1024) {
            buffer[len++] = ch;
        }
    }
    buffer[len] = '\0';
    return res_len;
}