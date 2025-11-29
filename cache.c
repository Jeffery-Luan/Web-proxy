#define _GNU_SOURCE

#include <stdio.h>
#include <string.h>
#include "proxy.h"
#include "cache.h"
#include "util.h"


/**
 * find cache in cache[], loop cache[] to match key and request
 * 
 * find, return index
 * not find, return -1
 */
int find_cache(char* request, int req_len, entry_t* cache, unsigned long t) {
    for (int i = 0; i < 10; i++) {
        if (cache[i].status == CACHE_OCCUPIED &&
            cache[i].key_len == req_len &&
            memcmp(cache[i].key, request, req_len) == 0) {
            cache[i].time = t;
            return i;
        }
    }
    return -1;
}

/**
 * find the min time cache to evict 
 */
void LRU_evict(entry_t* cache) {
    int evict_index = 0;
    unsigned long min_time = cache[0].time;

    for (int i=1; i<10; i++) {
        if (cache[i].time < min_time) {
            min_time = cache[i].time;
            evict_index = i;
        }
    }

    // find the evict index, evict it and print the line
    char host[256], uri[1024];
    fetch_host(cache[evict_index].key, host, cache[evict_index].key_len);
    fetch_uri(cache[evict_index].key, uri, cache[evict_index].key_len);
    
    printf("Evicting %s %s from cache\r\n", host, uri);
    fflush(stdout);

    cache[evict_index].status = CACHE_EMPTY;
}

/**
 * find the Cache-Control and return int 
 * 
 * return 1, find the specific str
 * return 0, not find 
 */
int is_valid_cache(char* response) {
    char* result = strstr(response, "Cache-Control:");
    if (!result) return 1;  // no Cache-Control → cache allowed

    char* end = strstr(result, "\r\n");
    if (!end) return 1;  // malformed header, treat as cacheable

    int line_len = end - result;
    char line[256];  
    if ((size_t)line_len >= sizeof(line)) line_len = sizeof(line) - 1;
    strncpy(line, result, line_len);
    line[line_len] = '\0';  // null-terminate

    if (strcasestr(line, "private") ||
        strcasestr(line, "no-store") ||
        strcasestr(line, "no-cache") ||
        strcasestr(line, "max-age=0") ||
        strcasestr(line, "must-revalidate") ||
        strcasestr(line, "proxy-revalidate")) {
        return 0;
    }

    return 1;
}


/**
 * find a empty cache in LRU and insert cache
 */
void insert_cache(char* request, char* response, int req_len, int res_len, entry_t* cache, unsigned long t) {
    for (int i = 0; i < 10; i++) {
        if (cache[i].status == CACHE_EMPTY) {
            memcpy(cache[i].key, request, req_len);
            cache[i].key_len = req_len;

            memcpy(cache[i].value, response, res_len);
            cache[i].val_len = res_len;

            cache[i].time = t;
            cache[i].status = CACHE_OCCUPIED;
            return;
        }
    }
}

