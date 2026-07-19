CC = gcc
CFLAGS = -Wall -Wextra -Wpedantic -std=c11 -g
LDFLAGS = -lm

BIN_DIR = bin
TARGET = $(BIN_DIR)/transform_bmp

SRCS = transform_bmp.c bmp.c
OBJS = $(SRCS:%.c=$(BIN_DIR)/%.o)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS) | $(BIN_DIR)
	$(CC) $(CFLAGS) $(OBJS) -o $(TARGET) $(LDFLAGS)

$(BIN_DIR)/transform_bmp.o: transform_bmp.c bmp.h parse_args.h | $(BIN_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BIN_DIR)/bmp.o: bmp.c bmp.h | $(BIN_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

clean:
	rm -rf $(BIN_DIR)