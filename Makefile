CC = gcc
CFLAGS = -std=c11 -O2 -Wall -Wextra
TARGET = autocomplete
SOURCES = src/main.c src/linear.c src/sorted_array.c src/trie.c src/mem_track.c

.PHONY: all run bench clean

all: $(TARGET)

$(TARGET): $(SOURCES) src/linear.h src/sorted_array.h src/trie.h src/mem_track.h
	$(CC) $(CFLAGS) -o $@ $(SOURCES)

run: $(TARGET)
	./$(TARGET)

bench: $(TARGET)
	mkdir -p results
	rm -f results/scaling_summary.csv
	./$(TARGET) --limit 10000
	./$(TARGET) --limit 25000
	./$(TARGET) --limit 50000
	./$(TARGET) --limit 100000

clean:
	rm -f $(TARGET)
