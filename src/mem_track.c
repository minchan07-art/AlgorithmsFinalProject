#include "mem_track.h"

#include <stdlib.h>
#include <string.h>

size_t current_bytes = 0;
size_t peak_bytes = 0;

static void record_allocation(size_t size)
{
    current_bytes += size;
    if (current_bytes > peak_bytes) {
        peak_bytes = current_bytes;
    }
}

void *track_malloc(size_t size)
{
    void *ptr = malloc(size);

    if (ptr != NULL) {
        record_allocation(size);
    }
    return ptr;
}

void *track_calloc(size_t nmemb, size_t size)
{
    void *ptr = calloc(nmemb, size);

    if (ptr != NULL) {
        record_allocation(nmemb * size);
    }
    return ptr;
}

char *track_strdup(const char *s)
{
    size_t size;
    char *copy;

    if (s == NULL) {
        return NULL;
    }

    size = strlen(s) + 1;
    copy = track_malloc(size);
    if (copy != NULL) {
        memcpy(copy, s, size);
    }
    return copy;
}

void track_free(void *ptr, size_t size)
{
    if (ptr == NULL) {
        return;
    }

    free(ptr);
    if (size <= current_bytes) {
        current_bytes -= size;
    } else {
        current_bytes = 0;
    }
}

void mem_reset(void)
{
    current_bytes = 0;
    peak_bytes = 0;
}

size_t mem_get_peak(void)
{
    return peak_bytes;
}
