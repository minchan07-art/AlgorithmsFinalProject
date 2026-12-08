#!/usr/bin/env python3
"""Generate deterministic dictionary and prefix-query input files."""

import random
import re
import sys
import urllib.error
import urllib.request
from pathlib import Path


WORD_LIST_URL = (
    "https://raw.githubusercontent.com/dwyl/english-words/master/words_alpha.txt"
)
WORD_COUNT = 100_000
QUERIES_PER_CATEGORY = 250
DATA_DIR = Path(__file__).resolve().parent.parent / "data"


def load_words():
    try:
        with urllib.request.urlopen(WORD_LIST_URL, timeout=30) as response:
            return response.read().decode("utf-8").splitlines()
    except (OSError, TimeoutError, urllib.error.URLError) as error:
        fallback = Path("/usr/share/dict/words")
        if not fallback.is_file():
            raise RuntimeError(
                f"Could not download the word list ({error}) and "
                f"{fallback} is unavailable"
            ) from error
        print(f"Download unavailable; using {fallback}", file=sys.stderr)
        return fallback.read_text(encoding="utf-8").splitlines()


def generate_queries(words):
    eligible = {
        "SHORT": [word for word in words if len(word) >= 1],
        "MEDIUM": [word for word in words if len(word) >= 3],
        "LONG": [word for word in words if len(word) >= 6],
    }

    queries = []
    for _ in range(QUERIES_PER_CATEGORY):
        word = random.choice(eligible["SHORT"])
        length = random.randint(1, min(2, len(word)))
        queries.append(("SHORT", word[:length]))

    for _ in range(QUERIES_PER_CATEGORY):
        word = random.choice(eligible["MEDIUM"])
        length = random.randint(3, min(5, len(word)))
        queries.append(("MEDIUM", word[:length]))

    for _ in range(QUERIES_PER_CATEGORY):
        word = random.choice(eligible["LONG"])
        length = random.randint(6, len(word))
        queries.append(("LONG", word[:length]))

    existing_prefixes = {
        word[:length]
        for word in words
        for length in range(3, min(6, len(word)) + 1)
    }
    for _ in range(QUERIES_PER_CATEGORY):
        while True:
            length = random.randint(3, 6)
            prefix = "".join(
                random.choices("abcdefghijklmnopqrstuvwxyz", k=length)
            )
            if prefix not in existing_prefixes:
                queries.append(("NONE", prefix))
                break

    return queries


def verify_outputs(words_path, queries_path):
    words = words_path.read_text(encoding="utf-8").splitlines()
    queries = queries_path.read_text(encoding="utf-8").splitlines()
    counts = {category: 0 for category in ("SHORT", "MEDIUM", "LONG", "NONE")}
    word_set = set(words)
    word_prefixes = {
        word[:length]
        for word in words
        for length in range(3, min(6, len(word)) + 1)
    }

    if len(words) != WORD_COUNT or len(word_set) != WORD_COUNT:
        raise RuntimeError(f"Expected {WORD_COUNT} unique words, got {len(words)}")
    if any(re.fullmatch(r"[a-z]+", word) is None for word in words):
        raise RuntimeError("The word file contains a non-lowercase or invalid word")

    for line in queries:
        category, prefix = line.split("\t")
        counts[category] += 1
        if category == "SHORT" and not 1 <= len(prefix) <= 2:
            raise RuntimeError(f"Invalid SHORT prefix: {prefix}")
        if category == "MEDIUM" and not 3 <= len(prefix) <= 5:
            raise RuntimeError(f"Invalid MEDIUM prefix: {prefix}")
        if category == "LONG" and len(prefix) < 6:
            raise RuntimeError(f"Invalid LONG prefix: {prefix}")
        if category == "NONE" and (
            not 3 <= len(prefix) <= 6 or prefix in word_prefixes
        ):
            raise RuntimeError(f"Invalid or matching NONE prefix: {prefix}")
        if category != "NONE" and not any(
            word.startswith(prefix) for word in words
        ):
            raise RuntimeError(f"{category} prefix does not match a word: {prefix}")

    if len(queries) != 4 * QUERIES_PER_CATEGORY or any(
        count != QUERIES_PER_CATEGORY for count in counts.values()
    ):
        raise RuntimeError(f"Unexpected query counts: {counts}")

    print(f"Total words: {len(words)}")
    print(f"Query lines: {len(queries)}")
    for category, count in counts.items():
        print(f"{category}: {count}")


def main():
    random.seed(42)
    valid_words = sorted(
        {
            word
            for word in load_words()
            if re.fullmatch(r"[a-z]+", word) is not None
        }
    )
    if len(valid_words) < WORD_COUNT:
        raise RuntimeError(
            f"Need at least {WORD_COUNT} valid words; found {len(valid_words)}"
        )

    sampled_words = random.sample(valid_words, WORD_COUNT)
    queries = generate_queries(sampled_words)

    DATA_DIR.mkdir(parents=True, exist_ok=True)
    words_path = DATA_DIR / "words_100k.txt"
    queries_path = DATA_DIR / "queries_1000.txt"
    words_path.write_text("\n".join(sampled_words) + "\n", encoding="utf-8")
    queries_path.write_text(
        "".join(f"{category}\t{prefix}\n" for category, prefix in queries),
        encoding="utf-8",
    )
    verify_outputs(words_path, queries_path)


if __name__ == "__main__":
    main()
