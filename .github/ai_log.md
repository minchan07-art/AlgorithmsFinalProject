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
## 5. Sorted Array & Trie Implementation (GitHub Copilot)
- **Tool:** GitHub Copilot (VS Code Agent Mode)
- **Prompt:** "Implement Approach 2 (Sorted Array + Binary Search) and Approach 3 (Trie) in C, following `.github/copilot-instructions.md`: `src/sorted_array.h/.c` using `qsort` and `lower_bound` binary search with `track_malloc`/`track_strdup`, `src/trie.h/.c` using 26-pointer nodes (`track_calloc`) with preorder DFS traversal, and update `Makefile` to compile with zero warnings."
- **What I got back / Outcome:** Copilot generated `sorted_array.h/.c` and `trie.h/.c` and updated the `Makefile`, compiling cleanly under `-O2 -Wall -Wextra` with zero warnings.

## 6. Unified Fairness Check & Scaling Benchmarks (GitHub Copilot)
- **Tool:** GitHub Copilot (VS Code Agent Mode)
- **Prompt:** "Update `src/main.c` and `Makefile` to benchmark Linear Scan, Sorted Array, and Trie under identical conditions with `--limit N` (`10000`, `25000`, `50000`, `100000`), verify that all 1,000 queries return identical match counts and sorted word lists across all three structures, assert zero memory leaks (`current_bytes == 0`), and output `results/benchmark_raw.csv` and `results/scaling_summary.csv` via `make bench`."
- **What I got back / Outcome:** Copilot updated `main.c` and `Makefile` and ran `make bench`, passing `FAIRNESS CHECK: PASS (1000/1000 queries matched)` across all four dictionary sizes with zero memory leaks and generating both CSV files.

## 7. Benchmark Visualization Plots (GitHub Copilot)
- **Tool:** GitHub Copilot (VS Code Agent Mode)
- **Prompt:** "Write and run `scripts/plot_results.py` using `pandas` and `matplotlib` to read `results/scaling_summary.csv` and `results/benchmark_raw.csv` and save three 300-DPI PNG charts inside `results/plots/`: `fig1_latency_by_category.png` (log-scale grouped bar chart at N=100,000), `fig2_scaling_trends.png` (Memory MB and Build Time ms across N=10k–100k), and `fig3_tradeoff_pareto.png` (Memory vs. MEDIUM latency scatter plot)."
- **What I got back / Outcome:** Copilot created and executed `scripts/plot_results.py`, generating all three 300-DPI PNG charts in `results/plots/` for inclusion in the final report.