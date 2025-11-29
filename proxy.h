#ifndef PROXY_H
#define PROXY_H

#include <time.h>

#define MAX_RESPONSE_LEN 100*1024

#define CACHE_EMPTY 1
#define CACHE_OCCUPIED 0


// for stage 2
typedef struct {
    char key[1024 + 1];
    int key_len;
    char value[MAX_RESPONSE_LEN + 1];
    int val_len;
    int status;  // occupied or empty
    //int value_len; // the real len
    unsigned long time;  // for LRU
    time_t timestamp;  // insert time 
    int max_age;  // TTL
} entry_t;

int create_listen_socket(char* port);
int create_client_socket(char* host, char* port);
int read_write_response(int serverfd, char* buffer, int clientfd);

#endif
