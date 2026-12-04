#include "linear.h"

#include "mem_track.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void allocation_failure(void)
{
    perror("dictionary allocation");
    exit(EXIT_FAILURE);
}

LinearDict linear_build(const char **words, size_t n)
{
    LinearDict dict = {NULL, 0};
    size_t i;

    if (n > SIZE_MAX / sizeof(*dict.words)) {
        errno = ENOMEM;
        allocation_failure();
    }

    if (n == 0) {
        return dict;
    }

    dict.words = track_malloc(n * sizeof(*dict.words));
    if (dict.words == NULL) {
        allocation_failure();
    }

    for (i = 0; i < n; ++i) {
        dict.words[i] = track_strdup(words[i]);
        if (dict.words[i] == NULL) {
            size_t j;

            for (j = 0; j < dict.count; ++j) {
                track_free(dict.words[j], strlen(dict.words[j]) + 1);
            }
            track_free(dict.words, n * sizeof(*dict.words));
            allocation_failure();
        }
        ++dict.count;
    }

    return dict;
}

size_t linear_search(const LinearDict *dict, const char *prefix,
                     const char **out_matches, size_t max_matches)
{
    size_t prefix_len = strlen(prefix);
    size_t matches = 0;
    size_t i;

    for (i = 0; i < dict->count; ++i) {
        if (strncmp(dict->words[i], prefix, prefix_len) == 0) {
            if (matches < max_matches) {
                out_matches[matches] = dict->words[i];
            }
            ++matches;
        }
    }

    return matches;
}

void linear_free(LinearDict *dict)
{
    size_t i;

    for (i = 0; i < dict->count; ++i) {
        track_free(dict->words[i], strlen(dict->words[i]) + 1);
    }
    track_free(dict->words, dict->count * sizeof(*dict->words));
    dict->words = NULL;
    dict->count = 0;
}
