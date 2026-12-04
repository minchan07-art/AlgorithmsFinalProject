# Project Rules
- Language: C11, compiled with `gcc -O2 -Wall -Wextra`.
- Track all dictionary heap allocations (including strings) via `src/mem_track.h` (`track_malloc`, `track_calloc`, `track_strdup`, `track_free`). Exclude query output buffers from dictionary memory.
- Measure time with `clock_gettime(CLOCK_MONOTONIC, ...)` in nanoseconds.
- Accumulate a `volatile size_t checksum` of match counts so `-O2` cannot optimize away benchmark loops.