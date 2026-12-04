#define _POSIX_C_SOURCE 200809L

#include "linear.h"
#include "mem_track.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static long long elapsed_ns(const struct timespec *start,
                            const struct timespec *end)
{
    return (long long)(end->tv_sec - start->tv_sec) * 1000000000LL
           + (long long)(end->tv_nsec - start->tv_nsec);
}

static void get_time(struct timespec *time)
{
    if (clock_gettime(CLOCK_MONOTONIC, time) != 0) {
        perror("clock_gettime");
        exit(EXIT_FAILURE);
    }
}

int main(void)
{
    static const char *source_words[] = {
        "apple", "autumn", "banana", "auto", "zebra", "author"
    };
    const size_t word_count = sizeof(source_words) / sizeof(source_words[0]);
    const char **out_matches = malloc(word_count * sizeof(*out_matches));
    const size_t query_iterations = 10;
    const char *const prefix = "aut";
    LinearDict dict;
    struct timespec start;
    struct timespec end;
    long long build_ns;
    long long query_ns;
    size_t peak_memory;
    size_t match_count;
    size_t i;
    volatile size_t checksum = 0;

    if (out_matches == NULL) {
        perror("query output allocation");
        return EXIT_FAILURE;
    }

    mem_reset();
    get_time(&start);
    dict = linear_build(source_words, word_count);
    get_time(&end);
    build_ns = elapsed_ns(&start, &end);
    peak_memory = mem_get_peak();

    get_time(&start);
    for (i = 0; i < query_iterations; ++i) {
        checksum += linear_search(&dict, prefix, out_matches, word_count);
    }
    get_time(&end);
    query_ns = elapsed_ns(&start, &end);
    match_count = linear_search(&dict, prefix, out_matches, word_count);

    printf("Peak dictionary memory: %zu bytes\n", peak_memory);
    printf("Build time: %.3f ms\n", (double)build_ns / 1000000.0);
    printf("Match count: %zu\n", match_count);
    printf("Matched words:");
    for (i = 0; i < match_count && i < word_count; ++i) {
        printf(" %s", out_matches[i]);
    }
    printf("\nAverage query latency: %lld ns\n",
           query_ns / (long long)query_iterations);
    printf("Checksum: %zu\n", (size_t)checksum);

    linear_free(&dict);
    free(out_matches);
    return EXIT_SUCCESS;
}
