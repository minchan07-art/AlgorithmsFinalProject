# Prefix Autocomplete Performance Comparison

This project compares three ways to find words that start with a prefix:

1. **Unsorted linear scan** (`src/linear.c`): Checks every word one by one.
2. **Sorted array** (`src/sorted_array.c`): Sorts the words and uses binary search.
3. **Prefix trie** (`src/trie.c`): Stores words in a character tree.

The C benchmark uses 100,000 words and 1,000 prefix queries. It compares build time, memory use, and query speed for short, medium, long, and no-match prefixes. The results are saved as CSV files.

### 1. Open the project terminal

Open a terminal in VS Code. Move into the project directory:

```bash
cd /workspaces/AlgorithmsFinalProject
```

### 2. Install the tools

This project needs `gcc` and `make`. It also needs Python only when you want to create charts.

In the terminal, enter:

```bash
sudo apt update
sudo apt install -y build-essential python3 python3-pip
python3 -m pip install --user matplotlib pandas numpy
```

### 3. Build the project

In the terminal, enter:

```bash
make
```

This compiles the C11 source code and creates the `autocomplete` executable.

To rebuild from scratch, enter:

```bash
make clean
make
```

### 4. Run the simulation

Run the full 100,000-word benchmark:

```bash
make run
```

Or run the executable directly:

```bash
./autocomplete
```

To test with fewer words, enter a number from 1 to 100,000:

```bash
./autocomplete --limit 10000
```

### 5. Run every dictionary size

Enter:

```bash
make bench
```

This runs 10,000, 25,000, 50,000, and 100,000 words. The terminal shows build time, memory use, and average query time for every algorithm.

## What the Results Mean

The benchmark writes files in `results/`:

- `benchmark_raw.csv`: Timing and match count for each query. Created by the full 100,000-word run.
- `scaling_summary.csv`: Build time, memory use, and category averages for each dictionary size.
- `plots/`: PNG charts created from the CSV files.

CSV values include the algorithm, query category, prefix, match count, and average latency in nanoseconds.

## Create the Charts

After running `make bench` or `make run`, enter:

```bash
python3 scripts/plot_results.py
```

This creates:

- `results/plots/fig1_latency_by_category.png`
- `results/plots/fig2_scaling_trends.png`
- `results/plots/fig3_tradeoff_pareto.png`


## Repository Structure

- `src/`: C implementations and benchmark code, including heap memory tracking.
- `data/`: Dictionary and prefix query files.
- `scripts/`: Dataset preparation and plotting scripts.
- `results/`: CSV output and generated plots.
- `Makefile`: Build and benchmark commands.