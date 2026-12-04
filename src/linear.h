#ifndef LINEAR_H
#define LINEAR_H

#include <stddef.h>

typedef struct {
    char **words;
    size_t count;
} LinearDict;

LinearDict linear_build(const char **words, size_t n);
size_t linear_search(const LinearDict *dict, const char *prefix,
                     const char **out_matches, size_t max_matches);
void linear_free(LinearDict *dict);

#endif
