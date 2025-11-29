#ifndef CACHE_H
#define CACHE_H

#include "proxy.h"

int find_cache(char* request, int req_len, entry_t cache[], unsigned long t);
void LRU_evict(entry_t* cache);
int is_valid_cache(char* response);
void insert_cache(char* request, char* response, int req_len, int res_len, entry_t* cache, unsigned long t);

#endif