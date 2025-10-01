#include "assembler.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void print_assembler_usage(const char* program_name) {
    printf("Usage: %s <input.asm> [output.vm]\n", program_name);
    printf("  input.asm  - Assembly source file\n");
    printf("  output.vm  - Bytecode output file (optional, defaults to input.vm)\n");
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        print_assembler_usage(argv[0]);
        return 1;
    }
    
    const char* input_file = argv[1];
    const char* output_file = argc > 2 ? argv[2] : NULL;
    
    // Generate output filename if not provided
    char default_output[256];
    if (!output_file) {
        strncpy(default_output, input_file, sizeof(default_output) - 1);
        default_output[sizeof(default_output) - 1] = '\0';
        
        char* dot = strrchr(default_output, '.');
        if (dot) {
            strcpy(dot, ".vm");
        } else {
            strcat(default_output, ".vm");
        }
        output_file = default_output;
    }
    
    printf("Assembling '%s' -> '%s'\n", input_file, output_file);
    
    // Create assembler
    assembler_t* asm_ctx = asm_create();
    if (!asm_ctx) {
        printf("Error: Could not create assembler\n");
        return 1;
    }
    
    // Assemble the file
    asm_result_t result = asm_assemble_file(asm_ctx, input_file);
    if (result != ASM_OK) {
        printf("Assembly failed: %s\n", asm_error_to_string(result));
        asm_destroy(asm_ctx);
        return 1;
    }
    
    printf("Assembly successful: %zu bytes generated\n", asm_ctx->bytecode_size);
    
    // Write output
    result = asm_write_output(asm_ctx, output_file);
    if (result != ASM_OK) {
        printf("Failed to write output: %s\n", asm_error_to_string(result));
        asm_destroy(asm_ctx);
        return 1;
    }
    
    printf("Bytecode written to '%s'\n", output_file);
    
    asm_destroy(asm_ctx);
    return 0;
}

// Note: This file should be compiled separately as an assembler utility
// gcc -o assembler assembler.c vm.c assembler_main.c