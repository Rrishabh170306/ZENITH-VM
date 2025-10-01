#include "vm.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void print_usage(const char* program_name) {
    printf("Usage: %s [options] <program.vm>\n", program_name);
    printf("Zenith Virtual Machine - Execute bytecode programs\n");
    printf("Options:\n");
    printf("  -h, --help     Show this help message\n");
    printf("  -d, --debug    Enable debug mode (step-by-step execution)\n");
    printf("  -m, --memory   Dump memory after execution\n");
    printf("  -s, --state    Dump VM state after execution\n");
    printf("  -v, --verbose  Enable verbose output\n");
}

const char* vm_error_to_string(vm_result_t error) {
    switch (error) {
        case VM_OK: return "OK";
        case VM_ERROR_INVALID_OPCODE: return "Invalid opcode";
        case VM_ERROR_STACK_OVERFLOW: return "Stack overflow";
        case VM_ERROR_STACK_UNDERFLOW: return "Stack underflow";
        case VM_ERROR_MEMORY_OUT_OF_BOUNDS: return "Memory out of bounds";
        case VM_ERROR_DIVISION_BY_ZERO: return "Division by zero";
        case VM_ERROR_HALT: return "Halted";
        default: return "Unknown error";
    }
}

int load_program_file(const char* filename, uint8_t** program, size_t* size) {
    FILE* file = fopen(filename, "rb");
    if (!file) {
        printf("Error: Could not open file '%s'\n", filename);
        return 0;
    }
    
    // Get file size
    fseek(file, 0, SEEK_END);
    *size = ftell(file);
    fseek(file, 0, SEEK_SET);
    
    // Allocate memory
    *program = (uint8_t*)malloc(*size);
    if (!*program) {
        printf("Error: Could not allocate memory for program\n");
        fclose(file);
        return 0;
    }
    
    // Read file
    size_t bytes_read = fread(*program, 1, *size, file);
    fclose(file);
    
    if (bytes_read != *size) {
        printf("Error: Could not read entire file\n");
        free(*program);
        return 0;
    }
    
    return 1;
}

void debug_mode(vm_t* vm) {
    printf("=== Debug Mode ===\n");
    printf("Commands: (s)tep, (r)un, (q)uit, (d)ump state, (m)emory dump\n");
    
    char command[256];
    while (vm->running) {
        printf("VM> ");
        if (!fgets(command, sizeof(command), stdin)) {
            break;
        }
        
        switch (command[0]) {
            case 's': {
                vm_result_t result = vm_step(vm);
                printf("Executed instruction at PC=0x%08X, Result: %s\n", 
                       vm->pc - 8, vm_error_to_string(result));
                if (result != VM_OK && result != VM_ERROR_HALT) {
                    printf("VM Error: %s\n", vm_error_to_string(result));
                    return;
                }
                break;
            }
            case 'r': {
                vm_result_t result = vm_run(vm);
                printf("VM finished with result: %s\n", vm_error_to_string(result));
                return;
            }
            case 'q':
                printf("Quitting debug mode\n");
                return;
            case 'd':
                vm_dump_state(vm);
                break;
            case 'm': {
                uint32_t start, end;
                printf("Enter memory range (start end): ");
                if (scanf("%u %u", &start, &end) == 2) {
                    vm_dump_memory(vm, start, end);
                }
                // Clear input buffer
                while (getchar() != '\n');
                break;
            }
            default:
                printf("Unknown command. Use s, r, q, d, or m\n");
                break;
        }
    }
}

int main(int argc, char* argv[]) {
    printf("Zenith Virtual Machine v1.0\n");
    printf("============================\n");
    
    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }
    
    // Parse command line arguments
    bool debug = false;
    bool dump_memory = false;
    bool dump_state = false;
    bool verbose = false;
    const char* program_file = NULL;
    
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        } else if (strcmp(argv[i], "-d") == 0 || strcmp(argv[i], "--debug") == 0) {
            debug = true;
        } else if (strcmp(argv[i], "-m") == 0 || strcmp(argv[i], "--memory") == 0) {
            dump_memory = true;
        } else if (strcmp(argv[i], "-s") == 0 || strcmp(argv[i], "--state") == 0) {
            dump_state = true;
        } else if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--verbose") == 0) {
            verbose = true;
        } else if (argv[i][0] != '-') {
            program_file = argv[i];
        } else {
            printf("Unknown option: %s\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
    }
    
    if (!program_file) {
        printf("Error: No program file specified\n");
        print_usage(argv[0]);
        return 1;
    }
    
    // Load program
    uint8_t* program;
    size_t program_size;
    if (!load_program_file(program_file, &program, &program_size)) {
        return 1;
    }
    
    if (verbose) {
        printf("Loaded program '%s' (%zu bytes)\n", program_file, program_size);
    }
    
    // Create and initialize VM
    vm_t* vm = vm_create();
    if (!vm) {
        printf("Error: Could not create VM\n");
        free(program);
        return 1;
    }
    
    // Load program into VM
    vm_result_t result = vm_load_program(vm, program, program_size);
    if (result != VM_OK) {
        printf("Error loading program: %s\n", vm_error_to_string(result));
        vm_destroy(vm);
        free(program);
        return 1;
    }
    
    if (verbose) {
        printf("Program loaded successfully\n");
    }
    
    // Execute program
    if (debug) {
        debug_mode(vm);
    } else {
        if (verbose) {
            printf("Starting execution...\n");
        }
        result = vm_run(vm);
        printf("\nProgram finished with result: %s\n", vm_error_to_string(result));
    }
    
    // Dump state/memory if requested
    if (dump_state) {
        vm_dump_state(vm);
    }
    
    if (dump_memory) {
        printf("Enter memory range to dump (start end): ");
        uint32_t start, end;
        if (scanf("%u %u", &start, &end) == 2) {
            vm_dump_memory(vm, start, end);
        } else {
            // Default to first 256 bytes
            vm_dump_memory(vm, 0, 255);
        }
    }
    
    // Cleanup
    vm_destroy(vm);
    free(program);
    
    return (result == VM_OK || result == VM_ERROR_HALT) ? 0 : 1;
}