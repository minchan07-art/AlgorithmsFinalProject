#include "trie.h"

#include "mem_track.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void allocation_failure(void)
{
    perror("trie allocation");
    exit(EXIT_FAILURE);
}

static void free_node(TrieNode *node)
{
    size_t i;

    if (node == NULL) {
        return;
    }
    for (i = 0; i < 26; ++i) {
        free_node(node->children[i]);
    }
    if (node->word != NULL) {
        track_free(node->word, strlen(node->word) + 1);
    }
    track_free(node, sizeof(*node));
}

static void invalid_word(TrieDict *dict)
{
    free_node(dict->root);
    dict->root = NULL;
    errno = EINVAL;
    perror("trie words must contain only lowercase a-z");
    exit(EXIT_FAILURE);
}

static void collect_words(const TrieNode *node, const char **out_matches,
                          size_t max_matches, size_t *matches)
{
    size_t i;

    if (node->is_end) {
        if (*matches < max_matches) {
            out_matches[*matches] = node->word;
        }
        ++*matches;
    }
    for (i = 0; i < 26; ++i) {
        if (node->children[i] != NULL) {
            collect_words(node->children[i], out_matches, max_matches,
                          matches);
        }
    }
}

TrieDict trie_build(const char **words, size_t n)
{
    TrieDict dict = {NULL};
    size_t i;

    dict.root = track_calloc(1, sizeof(*dict.root));
    if (dict.root == NULL) {
        allocation_failure();
    }

    for (i = 0; i < n; ++i) {
        TrieNode *node = dict.root;
        const char *character;

        for (character = words[i]; *character != '\0'; ++character) {
            size_t child_index;

            if (*character < 'a' || *character > 'z') {
                invalid_word(&dict);
            }
            child_index = (size_t)(*character - 'a');
            if (node->children[child_index] == NULL) {
                node->children[child_index] =
                    track_calloc(1, sizeof(*node));
                if (node->children[child_index] == NULL) {
                    free_node(dict.root);
                    dict.root = NULL;
                    allocation_failure();
                }
            }
            node = node->children[child_index];
        }

        if (!node->is_end) {
            node->word = track_strdup(words[i]);
            if (node->word == NULL) {
                free_node(dict.root);
                dict.root = NULL;
                allocation_failure();
            }
            node->is_end = true;
        }
    }

    return dict;
}

size_t trie_search(const TrieDict *dict, const char *prefix,
                   const char **out_matches, size_t max_matches)
{
    const TrieNode *node = dict->root;
    const char *character;
    size_t matches = 0;

    for (character = prefix; *character != '\0'; ++character) {
        size_t child_index;

        if (*character < 'a' || *character > 'z') {
            return 0;
        }
        child_index = (size_t)(*character - 'a');
        if (node == NULL || node->children[child_index] == NULL) {
            return 0;
        }
        node = node->children[child_index];
    }

    if (node != NULL) {
        collect_words(node, out_matches, max_matches, &matches);
    }
    return matches;
}

void trie_free(TrieDict *dict)
{
    free_node(dict->root);
    dict->root = NULL;
}
