#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>   // for strncasecmp
#include <unistd.h>
#include "util.h"

/**
 * find the start of the lastline and return index 
 */
int find_lastline_start(char* request, int req_len) {
    for (int i = req_len - 4; i >= 1; i--) {
        if (request[i] == '\n' && request[i - 1] == '\r') {
            return i + 1;
        }
    }
    return 0;
}

/**
 * read client's request
 */
int read_request(int sockfd, char* request) {
    char c;
    int req_len = 0;
    while (read(sockfd, &c, sizeof(c)) > 0 && req_len < 100*1024) {
        request[req_len++] = c;
        if (req_len >= 4 &&
            request[req_len-1]=='\n' && request[req_len-2]=='\r' &&
            request[req_len-3]=='\n' && request[req_len-4]=='\r') {
            break;
        }
    }
    request[req_len] = '\0';  // add NULL terminator 
    return req_len;
}


/**
 * 
 */
void print_tail(char* request, int req_len) {
    int start = find_lastline_start(request, req_len);
    printf("Request tail ");
    for (int i=start; i<req_len-4; i++) {
        putchar(request[i]);
    }
    putchar('\r');
    putchar('\n');
    fflush(stdout);
}

void fetch_uri(char* request, char* uri, int req_len) {
    int i = 0;

    while (i < req_len && request[i] != ' ') i++;
    if (i >= req_len) {
        uri[0] = '\0';
        return;
    }
    i++;

    int j = 0;
    while (i < req_len && request[i] != ' ') {
        uri[j++] = request[i++];
    }
    uri[j] = '\0';
}

/**
 * fetch the host from request to host var
 */
void fetch_host(char* request, char* host, int req_len) {
    request[req_len] = '\0';
    char* host_line = strstr(request, "Host: ");
    if (!host_line) {
        host[0] = '\0';
        return;
    }
    char* host_start = host_line + 6;  // the start we wanted
    int i = 0;
    while (host_start[i] != '\r' && host_start[i] != '\n' && host_start[i] != ':') {
        host[i] = host_start[i];
        i++;
    }
    host[i] = '\0';
}

void print_host_uri(char* host, char* uri) {
    printf("GETting %s %s\r\n", host, uri);
    fflush(stdout);
}


int fetch_content_length(char* buffer) {
    // make a copy of the buffer, since strtok will modify it
    char temp[2048];
    strncpy(temp, buffer, sizeof(temp) - 1);
    temp[sizeof(temp) - 1] = '\0';

    char* line = strtok(temp, "\r\n");
    while (line != NULL) {
        if (strncasecmp(line, "Content-Length:", 15) == 0) {
            // skip possible extra space
            char* value = line + 15;
            while (*value == ' ') value++;

            int length = atoi(value);
            printf("Response body length %d\r\n", length);
            fflush(stdout);
  
            return length;
        }
        line = strtok(NULL, "\r\n");
    }

    return 0;
}


void split_host_port(const char* hostport, char* host, char* port) {
    const char* colon = strchr(hostport, ':');
    if (colon) {
        size_t len = colon - hostport;
        strncpy(host, hostport, len);
        host[len] = '\0';
        strcpy(port, colon + 1);
    } else {
        strcpy(host, hostport);
        strcpy(port, "80"); // default port
    }
}

const char* extract_path(const char* uri) {
    const char* p = strstr(uri, "://");
    if (!p) return "/";
    p += 3;
    p = strchr(p, '/');
    return p ? p : "/";
}