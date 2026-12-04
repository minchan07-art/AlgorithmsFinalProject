#ifndef MEM_TRACK_H
#define MEM_TRACK_H

#include <stddef.h>

extern size_t current_bytes;
extern size_t peak_bytes;

void *track_malloc(size_t size);
void *track_calloc(size_t nmemb, size_t size);
char *track_strdup(const char *s);
void track_free(void *ptr, size_t size);
void mem_reset(void);
size_t mem_get_peak(void);

#endif
