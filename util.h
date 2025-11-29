#ifndef UTIL_H
#define UTIL_H

int read_request(int sockfd, char* request);
void print_tail(char* request, int req_len);
void fetch_uri(char* request, char* uri, int req_len);
void fetch_host(char* request, char* host, int req_len);
void print_host_uri(char* host, char* uri);
int fetch_content_length(char* buffer);
void split_host_port(const char* hostport, char* host, char* port);
const char* extract_path(const char* uri);

#endif
