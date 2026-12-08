#ifndef SORTED_ARRAY_H
#define SORTED_ARRAY_H

#include <stddef.h>

typedef struct {
    char **words;
    size_t count;
} SortedDict;

SortedDict sorted_build(const char **words, size_t n);
size_t sorted_search(const SortedDict *dict, const char *prefix,
                     const char **out_matches, size_t max_matches);
void sorted_free(SortedDict *dict);

#endif
