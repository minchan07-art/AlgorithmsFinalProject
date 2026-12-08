#include "sorted_array.h"

#include "mem_track.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void allocation_failure(void)
{
    perror("sorted dictionary allocation");
    exit(EXIT_FAILURE);
}

static int compare_words(const void *left, const void *right)
{
    const char *const *left_word = left;
    const char *const *right_word = right;

    return strcmp(*left_word, *right_word);
}

SortedDict sorted_build(const char **words, size_t n)
{
    SortedDict dict = {NULL, 0};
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

    qsort(dict.words, dict.count, sizeof(*dict.words), compare_words);
    return dict;
}

size_t sorted_search(const SortedDict *dict, const char *prefix,
                     const char **out_matches, size_t max_matches)
{
    size_t prefix_len = strlen(prefix);
    size_t low = 0;
    size_t high = dict->count;
    size_t matches = 0;
    size_t i;

    while (low < high) {
        size_t middle = low + (high - low) / 2;

        if (strcmp(dict->words[middle], prefix) < 0) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }

    for (i = low; i < dict->count; ++i) {
        if (strncmp(dict->words[i], prefix, prefix_len) != 0) {
            break;
        }
        if (matches < max_matches) {
            out_matches[matches] = dict->words[i];
        }
        ++matches;
    }

    return matches;
}

void sorted_free(SortedDict *dict)
{
    size_t i;

    for (i = 0; i < dict->count; ++i) {
        track_free(dict->words[i], strlen(dict->words[i]) + 1);
    }
    track_free(dict->words, dict->count * sizeof(*dict->words));
    dict->words = NULL;
    dict->count = 0;
}
