#ifndef TRIE_H
#define TRIE_H

#include <stdbool.h>
#include <stddef.h>

typedef struct TrieNode {
    struct TrieNode *children[26];
    bool is_end;
    char *word;
} TrieNode;

typedef struct {
    TrieNode *root;
} TrieDict;

TrieDict trie_build(const char **words, size_t n);
size_t trie_search(const TrieDict *dict, const char *prefix,
                   const char **out_matches, size_t max_matches);
void trie_free(TrieDict *dict);

#endif
