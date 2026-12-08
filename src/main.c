#define _POSIX_C_SOURCE 200809L

#include "linear.h"
#include "mem_track.h"
#include "sorted_array.h"
#include "trie.h"

#include <errno.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>

#define WORDS_PATH "data/words_100k.txt"
#define QUERIES_PATH "data/queries_1000.txt"
#define RESULTS_DIR "results"
#define RAW_RESULTS_PATH RESULTS_DIR "/benchmark_raw.csv"
#define SCALING_RESULTS_PATH RESULTS_DIR "/scaling_summary.csv"
#define DEFAULT_WORD_LIMIT 100000
#define QUERY_COUNT 1000
#define QUERY_REPETITIONS 10

typedef struct {
    const char *category;
    char *prefix;
    size_t match_count;
    double avg_ns;
} QueryResult;

typedef enum {
    LINEAR_SCAN,
    SORTED_ARRAY,
    TRIE
} Algorithm;

typedef union {
    LinearDict linear;
    SortedDict sorted;
    TrieDict trie;
} Dictionary;

typedef struct {
    double build_ms;
    size_t memory_bytes;
    double category_means[4];
} BenchmarkSummary;

static void fail(const char *message)
{
    perror(message);
    exit(EXIT_FAILURE);
}

static void get_time(struct timespec *time)
{
    if (clock_gettime(CLOCK_MONOTONIC, time) != 0) {
        fail("clock_gettime");
    }
}

static long long elapsed_ns(const struct timespec *start,
                            const struct timespec *end)
{
    return (long long)(end->tv_sec - start->tv_sec) * 1000000000LL
           + (long long)(end->tv_nsec - start->tv_nsec);
}

static char *copy_string(const char *string)
{
    size_t length = strlen(string) + 1;
    char *copy = malloc(length);

    if (copy == NULL) {
        fail("malloc");
    }
    memcpy(copy, string, length);
    return copy;
}

static char **load_words(size_t word_limit, size_t *word_count)
{
    FILE *file = fopen(WORDS_PATH, "r");
    char **words = NULL;
    char *line = NULL;
    size_t line_capacity = 0;
    size_t words_capacity = 0;
    ssize_t line_length;

    if (file == NULL) {
        fail(WORDS_PATH);
    }

    while (*word_count < word_limit
           && (line_length = getline(&line, &line_capacity, file)) != -1) {
        char **grown_words;

        while (line_length > 0
               && (line[line_length - 1] == '\n'
                   || line[line_length - 1] == '\r')) {
            line[--line_length] = '\0';
        }
        if (*word_count == words_capacity) {
            size_t new_capacity =
                words_capacity == 0 ? 1024 : words_capacity * 2;

            if (new_capacity > word_limit) {
                new_capacity = word_limit;
            }
            grown_words = realloc(words, new_capacity * sizeof(*words));
            if (grown_words == NULL) {
                fail("realloc");
            }
            words = grown_words;
            words_capacity = new_capacity;
        }
        words[*word_count] = copy_string(line);
        ++*word_count;
    }

    if (ferror(file)) {
        fail("reading " WORDS_PATH);
    }
    free(line);
    if (fclose(file) != 0) {
        fail("closing " WORDS_PATH);
    }
    if (*word_count != word_limit) {
        fprintf(stderr, "Expected at least %zu words; got %zu\n",
                word_limit, *word_count);
        exit(EXIT_FAILURE);
    }
    return words;
}

static const char *valid_category(const char *category)
{
    static const char *const categories[] = {
        "SHORT", "MEDIUM", "LONG", "NONE"
    };
    size_t i;

    for (i = 0; i < sizeof(categories) / sizeof(categories[0]); ++i) {
        if (strcmp(category, categories[i]) == 0) {
            return categories[i];
        }
    }
    return NULL;
}

static QueryResult *load_queries(size_t *query_count)
{
    FILE *file = fopen(QUERIES_PATH, "r");
    QueryResult *queries = NULL;
    char *line = NULL;
    size_t line_capacity = 0;
    size_t queries_capacity = 0;
    ssize_t line_length;

    if (file == NULL) {
        fail(QUERIES_PATH);
    }

    while ((line_length = getline(&line, &line_capacity, file)) != -1) {
        char *separator;
        const char *category;
        QueryResult *grown_queries;

        while (line_length > 0
               && (line[line_length - 1] == '\n'
                   || line[line_length - 1] == '\r')) {
            line[--line_length] = '\0';
        }
        separator = strchr(line, '\t');
        if (separator == NULL) {
            errno = EINVAL;
            fail("invalid query line");
        }
        *separator = '\0';
        category = valid_category(line);
        if (category == NULL || separator[1] == '\0') {
            errno = EINVAL;
            fail("invalid query line");
        }
        if (*query_count == queries_capacity) {
            size_t new_capacity =
                queries_capacity == 0 ? 128 : queries_capacity * 2;

            grown_queries = realloc(queries,
                                    new_capacity * sizeof(*queries));
            if (grown_queries == NULL) {
                fail("realloc");
            }
            queries = grown_queries;
            queries_capacity = new_capacity;
        }
        queries[*query_count].category = category;
        queries[*query_count].prefix = copy_string(separator + 1);
        queries[*query_count].match_count = 0;
        queries[*query_count].avg_ns = 0.0;
        ++*query_count;
    }

    if (ferror(file)) {
        fail("reading " QUERIES_PATH);
    }
    free(line);
    if (fclose(file) != 0) {
        fail("closing " QUERIES_PATH);
    }
    return queries;
}

static size_t category_index(const char *category)
{
    if (strcmp(category, "SHORT") == 0) {
        return 0;
    }
    if (strcmp(category, "MEDIUM") == 0) {
        return 1;
    }
    if (strcmp(category, "LONG") == 0) {
        return 2;
    }
    return 3;
}

static int compare_word_pointers(const void *left, const void *right)
{
    const char *const *left_word = left;
    const char *const *right_word = right;

    return strcmp(*left_word, *right_word);
}

static void build_dictionary(Algorithm algorithm, const char **words,
                             size_t word_count, Dictionary *dict)
{
    switch (algorithm) {
    case LINEAR_SCAN:
        dict->linear = linear_build(words, word_count);
        break;
    case SORTED_ARRAY:
        dict->sorted = sorted_build(words, word_count);
        break;
    case TRIE:
        dict->trie = trie_build(words, word_count);
        break;
    }
}

static size_t search_dictionary(Algorithm algorithm, const Dictionary *dict,
                                const char *prefix,
                                const char **out_matches,
                                size_t max_matches)
{
    switch (algorithm) {
    case LINEAR_SCAN:
        return linear_search(&dict->linear, prefix, out_matches,
                             max_matches);
    case SORTED_ARRAY:
        return sorted_search(&dict->sorted, prefix, out_matches,
                             max_matches);
    case TRIE:
        return trie_search(&dict->trie, prefix, out_matches, max_matches);
    }
    return 0;
}

static void free_dictionary(Algorithm algorithm, Dictionary *dict)
{
    switch (algorithm) {
    case LINEAR_SCAN:
        linear_free(&dict->linear);
        break;
    case SORTED_ARRAY:
        sorted_free(&dict->sorted);
        break;
    case TRIE:
        trie_free(&dict->trie);
        break;
    }
}

static void verify_fairness(const char **words, size_t word_count,
                            QueryResult *queries, size_t query_count,
                            const char **linear_matches,
                            const char **sorted_matches,
                            const char **trie_matches)
{
    Dictionary linear_dict;
    Dictionary sorted_dict;
    Dictionary trie_dict;
    size_t i;

    mem_reset();
    build_dictionary(LINEAR_SCAN, words, word_count, &linear_dict);
    build_dictionary(SORTED_ARRAY, words, word_count, &sorted_dict);
    build_dictionary(TRIE, words, word_count, &trie_dict);

    for (i = 0; i < query_count; ++i) {
        size_t linear_count =
            search_dictionary(LINEAR_SCAN, &linear_dict, queries[i].prefix,
                              linear_matches, word_count);
        size_t sorted_count =
            search_dictionary(SORTED_ARRAY, &sorted_dict, queries[i].prefix,
                              sorted_matches, word_count);
        size_t trie_count =
            search_dictionary(TRIE, &trie_dict, queries[i].prefix,
                              trie_matches, word_count);
        size_t j;

        qsort(linear_matches, linear_count, sizeof(*linear_matches),
              compare_word_pointers);
        if (linear_count != sorted_count || linear_count != trie_count) {
            fprintf(stderr,
                    "FAIRNESS CHECK: mismatch on query %zu (%s): "
                    "linear=%zu sorted=%zu trie=%zu\n",
                    i + 1, queries[i].prefix, linear_count, sorted_count,
                    trie_count);
            exit(EXIT_FAILURE);
        }
        for (j = 0; j < linear_count; ++j) {
            if (strcmp(linear_matches[j], sorted_matches[j]) != 0
                || strcmp(linear_matches[j], trie_matches[j]) != 0) {
                fprintf(stderr,
                        "FAIRNESS CHECK: word mismatch on query %zu (%s)\n",
                        i + 1, queries[i].prefix);
                exit(EXIT_FAILURE);
            }
        }
    }

    free_dictionary(LINEAR_SCAN, &linear_dict);
    free_dictionary(SORTED_ARRAY, &sorted_dict);
    free_dictionary(TRIE, &trie_dict);
    if (current_bytes != 0) {
        fprintf(stderr, "Memory tracking leak after fairness check: %zu bytes\n",
                current_bytes);
        exit(EXIT_FAILURE);
    }
    printf("FAIRNESS CHECK: PASS (%zu/%zu queries matched)\n",
           query_count, query_count);
}

static void ensure_results_directory(void)
{
    if (mkdir(RESULTS_DIR, 0755) != 0 && errno != EEXIST) {
        fail("creating " RESULTS_DIR);
    }
}

static FILE *open_raw_results(void)
{
    FILE *file = fopen(RAW_RESULTS_PATH, "w");

    if (file == NULL) {
        fail(RAW_RESULTS_PATH);
    }
    if (fprintf(file, "algorithm,category,prefix,match_count,avg_ns\n") < 0) {
        fail("writing raw results header");
    }
    return file;
}

static FILE *open_scaling_results(void)
{
    FILE *file = fopen(SCALING_RESULTS_PATH, "a+");
    long end_position;

    if (file == NULL) {
        fail(SCALING_RESULTS_PATH);
    }
    if (fseek(file, 0, SEEK_END) != 0) {
        fail("seeking scaling results");
    }
    end_position = ftell(file);
    if (end_position < 0) {
        fail("checking scaling results");
    }
    if (end_position == 0
        && fprintf(file,
                   "N,algorithm,build_ms,memory_bytes,avg_ns_short,"
                   "avg_ns_medium,avg_ns_long,avg_ns_none\n") < 0) {
        fail("writing scaling results header");
    }
    return file;
}

static const char *algorithm_name(Algorithm algorithm)
{
    switch (algorithm) {
    case LINEAR_SCAN:
        return "linear_scan";
    case SORTED_ARRAY:
        return "sorted_array";
    case TRIE:
        return "trie";
    }
    return "unknown";
}

static BenchmarkSummary run_benchmark(
    Algorithm algorithm, const char **words, size_t word_count,
    QueryResult *queries, size_t query_count, const char **out_matches,
    FILE *raw_results)
{
    Dictionary dict;
    struct timespec start;
    struct timespec end;
    long long build_ns;
    BenchmarkSummary summary = {0.0, 0, {0.0, 0.0, 0.0, 0.0}};
    double latency_sums[4] = {0.0, 0.0, 0.0, 0.0};
    size_t category_counts[4] = {0, 0, 0, 0};
    size_t i;
    volatile size_t checksum = 0;

    mem_reset();
    get_time(&start);
    build_dictionary(algorithm, words, word_count, &dict);
    get_time(&end);
    build_ns = elapsed_ns(&start, &end);
    summary.build_ms = (double)build_ns / 1000000.0;
    summary.memory_bytes = mem_get_peak();

    for (i = 0; i < query_count; ++i) {
        struct timespec query_start;
        struct timespec query_end;
        long long query_total_ns;
        size_t repetition;
        size_t index = category_index(queries[i].category);

        get_time(&query_start);
        for (repetition = 0; repetition < QUERY_REPETITIONS; ++repetition) {
            size_t matches =
                search_dictionary(algorithm, &dict, queries[i].prefix,
                                  out_matches, word_count);

            queries[i].match_count = matches;
            checksum += matches;
        }
        get_time(&query_end);
        query_total_ns = elapsed_ns(&query_start, &query_end);
        queries[i].avg_ns =
            (double)query_total_ns / (double)QUERY_REPETITIONS;
        latency_sums[index] += queries[i].avg_ns;
        ++category_counts[index];

        if (raw_results != NULL
            && fprintf(raw_results, "%s,%s,%s,%zu,%.2f\n",
                       algorithm_name(algorithm), queries[i].category,
                       queries[i].prefix, queries[i].match_count,
                       queries[i].avg_ns) < 0) {
            fail("writing raw query results");
        }
    }

    for (i = 0; i < 4; ++i) {
        summary.category_means[i] =
            category_counts[i] == 0
                ? 0.0
                : latency_sums[i] / (double)category_counts[i];
    }

    printf("%s checksum: %zu\n", algorithm_name(algorithm),
           (size_t)checksum);
    free_dictionary(algorithm, &dict);
    if (current_bytes != 0) {
        fprintf(stderr, "%s memory tracking leak: %zu bytes remain\n",
                algorithm_name(algorithm), current_bytes);
        exit(EXIT_FAILURE);
    }
    return summary;
}

static size_t parse_word_limit(int argc, char **argv)
{
    char *end;
    uintmax_t value;

    if (argc == 1) {
        return DEFAULT_WORD_LIMIT;
    }
    if (argc != 3 || strcmp(argv[1], "--limit") != 0) {
        fprintf(stderr, "Usage: %s [--limit N]\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    errno = 0;
    value = strtoumax(argv[2], &end, 10);
    if (errno == ERANGE || end == argv[2] || *end != '\0'
        || value == 0 || value > DEFAULT_WORD_LIMIT) {
        fprintf(stderr, "Invalid word limit: %s (expected 1..%d)\n",
                argv[2], DEFAULT_WORD_LIMIT);
        exit(EXIT_FAILURE);
    }
    return (size_t)value;
}

int main(int argc, char **argv)
{
    size_t word_limit = parse_word_limit(argc, argv);
    size_t word_count = 0;
    size_t query_count = 0;
    char **source_words = load_words(word_limit, &word_count);
    QueryResult *queries = load_queries(&query_count);
    const char **linear_matches;
    const char **sorted_matches;
    const char **trie_matches;
    const char **timed_matches;
    FILE *raw_results = NULL;
    FILE *scaling_results;
    Algorithm algorithms[] = {LINEAR_SCAN, SORTED_ARRAY, TRIE};
    size_t i;

    if (query_count != QUERY_COUNT) {
        fprintf(stderr, "Expected %d queries; got %zu\n", QUERY_COUNT,
                query_count);
        return EXIT_FAILURE;
    }
    linear_matches = malloc(word_count * sizeof(*linear_matches));
    sorted_matches = malloc(word_count * sizeof(*sorted_matches));
    trie_matches = malloc(word_count * sizeof(*trie_matches));
    timed_matches = malloc(word_count * sizeof(*timed_matches));
    if (linear_matches == NULL || sorted_matches == NULL
        || trie_matches == NULL || timed_matches == NULL) {
        fail("malloc query output");
    }

    verify_fairness((const char **)source_words, word_count, queries,
                    query_count, linear_matches, sorted_matches, trie_matches);

    ensure_results_directory();
    if (word_limit == DEFAULT_WORD_LIMIT) {
        raw_results = open_raw_results();
    }
    scaling_results = open_scaling_results();

    for (i = 0; i < sizeof(algorithms) / sizeof(algorithms[0]); ++i) {
        BenchmarkSummary summary =
            run_benchmark(algorithms[i], (const char **)source_words,
                          word_count, queries, query_count, timed_matches,
                          raw_results);
        size_t category;

        if (fprintf(scaling_results,
                    "%zu,%s,%.3f,%zu,%.2f,%.2f,%.2f,%.2f\n",
                    word_count, algorithm_name(algorithms[i]),
                    summary.build_ms, summary.memory_bytes,
                    summary.category_means[0], summary.category_means[1],
                    summary.category_means[2], summary.category_means[3]) < 0) {
            fail("writing scaling results");
        }

        printf("%s: build %.3f ms, memory %zu bytes\n",
               algorithm_name(algorithms[i]), summary.build_ms,
               summary.memory_bytes);
        for (category = 0; category < 4; ++category) {
            static const char *const categories[] = {
                "SHORT", "MEDIUM", "LONG", "NONE"
            };

            printf("  %-6s %.2f ns\n", categories[category],
                   summary.category_means[category]);
        }
    }

    if (raw_results != NULL && fclose(raw_results) != 0) {
        fail("closing raw results");
    }
    if (fclose(scaling_results) != 0) {
        fail("closing scaling results");
    }

    for (i = 0; i < word_count; ++i) {
        free(source_words[i]);
    }
    free(source_words);
    for (i = 0; i < query_count; ++i) {
        free(queries[i].prefix);
    }
    free(queries);
    free(linear_matches);
    free(sorted_matches);
    free(trie_matches);
    free(timed_matches);
    return EXIT_SUCCESS;
}
