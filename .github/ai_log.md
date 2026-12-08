# AI Usage Log

## 1. Project Planning & Benchmark Architecture (Gemini)
- **Tool:** Gemini
- **What I asked:** Asked for a step-by-step execution plan to implement my midterm Autocomplete Optimization design in C, how to structure fair memory (`malloc` wrapper) and nanosecond timing benchmarks, and prompts to guide GitHub Copilot Agent Mode.
- **What I got back / Outcome:** Received a phased implementation plan, `.github/copilot-instructions.md` rules (enforcing `-O2` volatile checksums, isolated `track_malloc` accounting, and fairness verification), and structured prompts for each stage.

## 2. Memory Tracker & Linear Scan Baseline (GitHub Copilot)
- **Tool:** GitHub Copilot (VS Code Agent Mode)
- **Prompt:** "Create the baseline C implementation for my Autocomplete Optimization project using `gcc -O2 -Wall -Wextra`: `src/mem_track.h/.c` (`track_malloc`, `track_calloc`, `track_strdup`, `track_free`, `mem_reset`, `mem_get_peak`), `src/linear.h/.c` (`linear_build`, `linear_search`, `linear_free`), a 6-word smoke test in `src/main.c` querying `'aut'` 10 times with `clock_gettime(CLOCK_MONOTONIC, ...)`, and a `Makefile`."
- **What I got back / Outcome:** Copilot generated `mem_track`, `linear`, the initial `main.c` smoke test, and `Makefile`, compiling cleanly with zero warnings and returning the 3 expected matches (`autumn`, `auto`, `author`).

## 3. Dataset & Test Query Suite Generation (GitHub Copilot)
- **Tool:** GitHub Copilot (VS Code Agent Mode)
- **Prompt:** "Write and run a Python script `scripts/prepare_data.py` to download a public English word list, filter strictly to lowercase `a-z` words, remove duplicates, sample 100,000 words with seed `42` into `data/words_100k.txt`, and generate `data/queries_1000.txt` with 1,000 queries (250 each for `SHORT` 1–2 chars, `MEDIUM` 3–5 chars, `LONG` 6+ chars, and `NONE` non-matching strings)."
- **What I got back / Outcome:** Copilot created and ran `scripts/prepare_data.py`, producing `data/words_100k.txt` (100,000 words) and `data/queries_1000.txt` (1,000 categorized prefixes).

## 4. Linear Scan Benchmark on 100k Dataset (GitHub Copilot)
- **Tool:** GitHub Copilot (VS Code Agent Mode)
- **Prompt:** "Update `src/main.c` and `Makefile` to load `data/words_100k.txt` and `data/queries_1000.txt`, measure `LinearDict` build time and peak heap bytes via `mem_track`, benchmark all 1,000 queries 10 times each using `clock_gettime`, export results to `results/linear_queries.csv`, and verify zero memory leaks."
- **What I got back / Outcome:** Copilot updated `main.c` to run the full 100,000-word Linear Scan benchmark, exported `results/linear_queries.csv`, and verified zero memory leaks after `linear_free()`.