#ifndef ASSEMBLER_H
#define ASSEMBLER_H

#include <stdint.h>
#include <stddef.h>

// Assembler result codes
typedef enum {
    ASM_OK,
    ASM_ERROR_INVALID_INSTRUCTION,
    ASM_ERROR_INVALID_REGISTER,
    ASM_ERROR_INVALID_IMMEDIATE,
    ASM_ERROR_LABEL_NOT_FOUND,
    ASM_ERROR_MEMORY_ALLOCATION,
    ASM_ERROR_FILE_IO
} asm_result_t;

// Label structure for jump targets
typedef struct label {
    char name[64];
    uint32_t address;
    struct label* next;
} label_t;

// Assembler context
typedef struct {
    uint8_t* bytecode;
    size_t bytecode_size;
    size_t bytecode_capacity;
    uint32_t current_address;
    label_t* labels;
    int line_number;
} assembler_t;

// Function declarations
assembler_t* asm_create(void);
void asm_destroy(assembler_t* asm_ctx);
asm_result_t asm_assemble_file(assembler_t* asm_ctx, const char* filename);
asm_result_t asm_assemble_string(assembler_t* asm_ctx, const char* source);
asm_result_t asm_write_output(assembler_t* asm_ctx, const char* filename);
const char* asm_error_to_string(asm_result_t error);

#endif // ASSEMBLER_H