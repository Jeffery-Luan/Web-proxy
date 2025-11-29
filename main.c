#define _POSIX_C_SOURCE 200112L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>      // for socket types
#include <sys/socket.h>     // for sockaddr_storage
#include "proxy.h"
#include "cache.h"
#include "util.h"

int enable_cache =  0;  // 0 means not enable cache logic; 1 means enable 

#define MAX_RESPONSE_LEN 100*1024

int main(int argc, char** argv) {
    if (argc < 3 || strcmp(argv[1], "-p") != 0) {
        fprintf(stderr, "Usage: %s -p port\n", argv[0]);
        exit(1);
    }

    char* port = argv[2];

    // check if -c flag is provided 
    if (argc == 4 && strcmp(argv[3], "-c") == 0) {
        enable_cache = 1;
    }


    // create a server listening socket to listening
    int sockfd = create_listen_socket(port);

    entry_t cache[10];
    int cache_count = 0;

    // initialize cache 
    for (int i=0; i<10; i++) {
        cache[i].status = CACHE_EMPTY;
    }


    unsigned int time = 0;  // 

    while (1) {
        // increament time by 1
        time++;

        struct sockaddr_storage client_addr;
        socklen_t addr_size = sizeof(client_addr);

         // create a socket as server side
        int newsockfd = accept(sockfd, (struct sockaddr*)&client_addr, &addr_size);
        if (newsockfd < 0) continue;

        printf("Accepted\r\n");
        fflush(stdout);

        // read client's request info
        char request[MAX_RESPONSE_LEN];
        memset(request, 0, sizeof(request));
        int req_len = read_request(newsockfd, request);

        // log the last line 
        print_tail(request, req_len);

        // fetch host
        char host[256];
        fetch_host(request, host, req_len);

        // TODO debug for stage 1
        // fetch URI
        char uri[1024];
        fetch_uri(request, uri, req_len);

        // print the request URI
        // print_host_uri(host, uri);

        // not connect to the origin server
        int cache_index = -1;  // init
        // check if we have recieved the request before return 
        // for stage 2

        const char* path = extract_path(uri);
        char forward_request[1024];
        int forward_len = 0;
        snprintf(forward_request, sizeof(forward_request),
            "GET %s HTTP/1.0\r\n"
            "Host: %s\r\n"
            "Connection: close\r\n"
            "\r\n", path, host);
        forward_len = strlen(forward_request);

        if (enable_cache) {
            if (forward_len < 2000) {
                // result here like index, -1 means not receieved
                cache_index = find_cache(request, req_len, cache, time);
                // find the cache (!= -1), continue logic 
                if (cache_index != -1) {
                    write(newsockfd, cache[cache_index].value, cache[cache_index].val_len);

                    printf("Serving %s %s from cache\r\n", host, uri);
                    fflush(stdout);
                    close(newsockfd);
                    continue;  // stop
                }
            }
        }

        // check if not recieved or the size too large
        if (req_len >= 2000 || cache_index == -1) {

            if (enable_cache && cache_count == 10) {
                LRU_evict(cache);
                cache_count--;
            }

            print_host_uri(host, uri);

            // connect remote server 
            int origin_server_fd = create_client_socket(host, "80");
        
            // forward request to server
            // write(origin_server_fd, request, req_len);  TODO

            write(origin_server_fd, forward_request, forward_len);

        
            // read server respond and write to client simultaneously
            char response[MAX_RESPONSE_LEN + 1];
            int res_len = read_write_response(origin_server_fd, response, newsockfd);
            // fetch content length from buffer and print 
            fetch_content_length(response);


            if (enable_cache) {
                // we have the free space to allocated
                // check if response is less than 100kiB, allocate 
                if (res_len < MAX_RESPONSE_LEN && forward_len < 2000) {
                    // stage 3
                    if (is_valid_cache(response)) {
                        insert_cache(request, response, req_len, res_len, cache, time);
                        cache_count++;
                    } else {
                        printf("Not caching %s %s\r\n", host, uri);
                        fflush(stdout);
                    }
                }
            }

            close(origin_server_fd);
            close(newsockfd);

        }        
    }

    return 0;
}