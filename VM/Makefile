# Makefile for Zenith Virtual Machine

CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -g -O2
VM_TARGET = zenith
ASM_TARGET = zenith-asm
VM_SOURCES = vm.c main.c assembler.c
ASM_SOURCES = vm.c assembler.c assembler_main.c
VM_OBJECTS = $(VM_SOURCES:.c=.o)
ASM_OBJECTS = $(ASM_SOURCES:.c=.o)
HEADERS = vm.h assembler.h

# Default target
all: $(VM_TARGET) $(ASM_TARGET)

# Build the main Zenith VM executable
$(VM_TARGET): vm.o main.o assembler.o
	$(CC) vm.o main.o assembler.o -o $(VM_TARGET)

# Build the Zenith assembler executable  
$(ASM_TARGET): vm.o assembler.o assembler_main.o
	$(CC) vm.o assembler.o assembler_main.o -o $(ASM_TARGET)

# Compile object files
%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

# Clean build artifacts
clean:
	del /Q *.o $(VM_TARGET).exe $(ASM_TARGET).exe 2>nul || echo "Nothing to clean"

# Clean and rebuild
rebuild: clean all

# Assemble and run a test program
test: $(VM_TARGET) $(ASM_TARGET)
	./$(ASM_TARGET) test_arithmetic.asm
	./$(VM_TARGET) test_arithmetic.vm

# Debug build
debug: CFLAGS += -DDEBUG -g3
debug: all

# Release build
release: CFLAGS += -O3 -DNDEBUG
release: all

# Install (copy to a bin directory)
install: all
	copy $(VM_TARGET).exe C:\bin\ 2>nul || echo "Install directory not found"
	copy $(ASM_TARGET).exe C:\bin\ 2>nul || echo "Install directory not found"

.PHONY: all clean rebuild test debug release install