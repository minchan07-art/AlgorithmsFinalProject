CC = gcc
CFLAGS = -std=c11 -O2 -Wall -Wextra
TARGET = autocomplete
SOURCES = src/main.c src/linear.c src/mem_track.c

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SOURCES) src/linear.h src/mem_track.h
	$(CC) $(CFLAGS) -o $@ $(SOURCES)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)
