# Makefile for Ferry Crossing Problem
# Operating Systems Homework 3
#
# Usage:
#   make        - Build the ferry_cross executable
#   make clean  - Remove compiled files

# Compiler and flags
CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -pthread

# Target executable name
TARGET = ferry_cross

# Source files
SOURCES = ferry_cross.c

# Build the executable
$(TARGET): $(SOURCES)
	$(CC) $(CFLAGS) -o $(TARGET) $(SOURCES)

# Clean up compiled files
clean:
	rm -f $(TARGET)

# Phony targets (not actual files)
.PHONY: clean

