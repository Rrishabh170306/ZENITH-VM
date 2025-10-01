#include "assembler.h"
#include "vm.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// Create assembler instance
assembler_t* asm_create(void) {
    assembler_t* asm_ctx = (assembler_t*)malloc(sizeof(assembler_t));
    if (!asm_ctx) return NULL;
    
    asm_ctx->bytecode_capacity = 1024;
    asm_ctx->bytecode = (uint8_t*)malloc(asm_ctx->bytecode_capacity);
    if (!asm_ctx->bytecode) {
        free(asm_ctx);
        return NULL;
    }
    
    asm_ctx->bytecode_size = 0;
    asm_ctx->current_address = 0;
    asm_ctx->labels = NULL;
    asm_ctx->line_number = 0;
    
    return asm_ctx;
}

// Destroy assembler instance
void asm_destroy(assembler_t* asm_ctx) {
    if (!asm_ctx) return;
    
    free(asm_ctx->bytecode);
    
    // Free labels
    label_t* current = asm_ctx->labels;
    while (current) {
        label_t* next = current->next;
        free(current);
        current = next;
    }
    
    free(asm_ctx);
}

// Expand bytecode buffer if needed
static asm_result_t asm_ensure_capacity(assembler_t* asm_ctx, size_t additional_bytes) {
    if (asm_ctx->bytecode_size + additional_bytes > asm_ctx->bytecode_capacity) {
        size_t new_capacity = asm_ctx->bytecode_capacity * 2;
        while (new_capacity < asm_ctx->bytecode_size + additional_bytes) {
            new_capacity *= 2;
        }
        
        uint8_t* new_bytecode = (uint8_t*)realloc(asm_ctx->bytecode, new_capacity);
        if (!new_bytecode) {
            return ASM_ERROR_MEMORY_ALLOCATION;
        }
        
        asm_ctx->bytecode = new_bytecode;
        asm_ctx->bytecode_capacity = new_capacity;
    }
    
    return ASM_OK;
}

// Add label
static asm_result_t asm_add_label(assembler_t* asm_ctx, const char* name) {
    label_t* label = (label_t*)malloc(sizeof(label_t));
    if (!label) return ASM_ERROR_MEMORY_ALLOCATION;
    
    strncpy(label->name, name, sizeof(label->name) - 1);
    label->name[sizeof(label->name) - 1] = '\0';
    label->address = asm_ctx->current_address;
    label->next = asm_ctx->labels;
    asm_ctx->labels = label;
    
    return ASM_OK;
}

// Find label address
static bool asm_find_label(assembler_t* asm_ctx, const char* name, uint32_t* address) {
    label_t* current = asm_ctx->labels;
    while (current) {
        if (strcmp(current->name, name) == 0) {
            *address = current->address;
            return true;
        }
        current = current->next;
    }
    return false;
}

// Helper function to split operands by comma and trim whitespace
static int split_operands(const char* operands, char operands_array[][32], int max_operands) {
    if (!operands || strlen(operands) == 0) return 0;
    
    char temp[256];
    strncpy(temp, operands, sizeof(temp) - 1);
    temp[sizeof(temp) - 1] = '\0';
    
    int count = 0;
    char* token = strtok(temp, ",");
    while (token && count < max_operands) {
        // Trim leading whitespace
        while (isspace(*token)) token++;
        
        // Copy to result array
        strncpy(operands_array[count], token, 31);
        operands_array[count][31] = '\0';
        
        // Trim trailing whitespace
        size_t len = strlen(operands_array[count]);
        while (len > 0 && isspace(operands_array[count][len - 1])) {
            operands_array[count][--len] = '\0';
        }
        
        count++;
        token = strtok(NULL, ",");
    }
    
    return count;
}

// Parse register number
static bool parse_register(const char* str, uint8_t* reg_num) {
    if (str[0] != 'r' && str[0] != 'R') return false;
    
    char* endptr;
    long num = strtol(str + 1, &endptr, 10);
    if (*endptr != '\0' || num < 0 || num >= VM_NUM_REGISTERS) {
        return false;
    }
    
    *reg_num = (uint8_t)num;
    return true;
}

// Parse immediate value (decimal or hex)
static bool parse_immediate(const char* str, uint32_t* value) {
    char* endptr;
    
    if (str[0] == '0' && (str[1] == 'x' || str[1] == 'X')) {
        // Hexadecimal
        *value = (uint32_t)strtoul(str, &endptr, 16);
    } else {
        // Decimal (may be negative)
        long signed_value = strtol(str, &endptr, 10);
        *value = (uint32_t)signed_value;
    }
    
    return *endptr == '\0';
}

// Emit instruction to bytecode
static asm_result_t asm_emit_instruction(assembler_t* asm_ctx, const instruction_t* instr) {
    asm_result_t result = asm_ensure_capacity(asm_ctx, 8);
    if (result != ASM_OK) return result;
    
    vm_encode_instruction(asm_ctx->bytecode, asm_ctx->current_address, instr);
    asm_ctx->bytecode_size += 8;
    asm_ctx->current_address += 8;
    
    return ASM_OK;
}

// Get opcode from mnemonic
static bool get_opcode(const char* mnemonic, opcode_t* opcode) {
    struct {
        const char* name;
        opcode_t code;
    } opcodes[] = {
        {"nop", OP_NOP}, {"halt", OP_HALT},
        {"add", OP_ADD}, {"sub", OP_SUB}, {"mul", OP_MUL}, {"div", OP_DIV}, {"mod", OP_MOD},
        {"load", OP_LOAD_IMM}, {"loadmem", OP_LOAD_MEM}, {"store", OP_STORE}, {"move", OP_MOVE},
        {"push", OP_PUSH}, {"pop", OP_POP},
        {"jmp", OP_JMP}, {"jz", OP_JZ}, {"jnz", OP_JNZ}, {"call", OP_CALL}, {"ret", OP_RET},
        {"cmp", OP_CMP}, {"jl", OP_JL}, {"jg", OP_JG}, {"jle", OP_JLE}, {"jge", OP_JGE},
        {"print", OP_PRINT_REG}, {"printc", OP_PRINT_CHAR}
    };
    
    for (size_t i = 0; i < sizeof(opcodes) / sizeof(opcodes[0]); i++) {
        if (strcmp(mnemonic, opcodes[i].name) == 0) {
            *opcode = opcodes[i].code;
            return true;
        }
    }
    
    return false;
}

// Parse and assemble a single line
static asm_result_t asm_parse_line(assembler_t* asm_ctx, char* line) {
    // Remove comments and trim whitespace
    char* comment = strchr(line, ';');
    if (comment) *comment = '\0';
    
    // Trim leading/trailing whitespace
    while (isspace(*line)) line++;
    
    size_t len = strlen(line);
    while (len > 0 && isspace(line[len - 1])) {
        line[--len] = '\0';
    }
    
    if (len == 0) return ASM_OK; // Empty line
    
    // Check for label
    char* colon = strchr(line, ':');
    if (colon) {
        *colon = '\0';
        asm_result_t result = asm_add_label(asm_ctx, line);
        if (result != ASM_OK) return result;
        
        // Continue parsing after the label
        line = colon + 1;
        while (isspace(*line)) line++;
        if (*line == '\0') return ASM_OK; // Label only
    }
    
    // Parse instruction
    char mnemonic[16];
    char operands[256] = "";
    
    int parsed = sscanf(line, "%15s %255[^\n]", mnemonic, operands);
    if (parsed < 1) {
        return ASM_OK; // Empty line after label
    }
    
    // Convert mnemonic to lowercase
    for (char* p = mnemonic; *p; p++) {
        *p = tolower(*p);
    }
    
    opcode_t opcode;
    if (!get_opcode(mnemonic, &opcode)) {
        printf("Error at line %d: Unknown instruction '%s'\n", asm_ctx->line_number, mnemonic);
        return ASM_ERROR_INVALID_INSTRUCTION;
    }
    
    instruction_t instr = {0};
    instr.opcode = opcode;
    
    // Parse operands based on instruction type
    switch (opcode) {
        case OP_NOP:
        case OP_HALT:
        case OP_RET:
            // No operands
            break;
            
        case OP_LOAD_IMM: {
            // load r1, immediate
            char ops[3][32];
            int op_count = split_operands(operands, ops, 3);
            if (op_count != 2) {
                printf("Error at line %d: LOAD requires register and immediate\n", asm_ctx->line_number);
                return ASM_ERROR_INVALID_INSTRUCTION;
            }
            
            if (!parse_register(ops[0], &instr.reg1)) {
                printf("Error at line %d: Invalid register '%s'\n", asm_ctx->line_number, ops[0]);
                return ASM_ERROR_INVALID_REGISTER;
            }
            if (!parse_immediate(ops[1], &instr.immediate)) {
                printf("Error at line %d: Invalid immediate value '%s'\n", asm_ctx->line_number, ops[1]);
                return ASM_ERROR_INVALID_IMMEDIATE;
            }
            break;
        }
        
        case OP_LOAD_MEM:
        case OP_STORE: {
            // loadmem r1, address / store r1, address
            char ops[2][32];
            int op_count = split_operands(operands, ops, 2);
            if (op_count != 2) {
                printf("Error at line %d: %s requires register and address\n", asm_ctx->line_number, mnemonic);
                return ASM_ERROR_INVALID_INSTRUCTION;
            }
            if (!parse_register(ops[0], &instr.reg1)) {
                printf("Error at line %d: Invalid register '%s'\n", asm_ctx->line_number, ops[0]);
                return ASM_ERROR_INVALID_REGISTER;
            }
            if (!parse_immediate(ops[1], &instr.immediate)) {
                printf("Error at line %d: Invalid address '%s'\n", asm_ctx->line_number, ops[1]);
                return ASM_ERROR_INVALID_IMMEDIATE;
            }
            break;
        }
        
        case OP_MOVE: {
            // move r1, r2
            char ops[2][32];
            int op_count = split_operands(operands, ops, 2);
            if (op_count != 2) {
                printf("Error at line %d: MOVE requires two registers\n", asm_ctx->line_number);
                return ASM_ERROR_INVALID_INSTRUCTION;
            }
            if (!parse_register(ops[0], &instr.reg1) || !parse_register(ops[1], &instr.reg2)) {
                printf("Error at line %d: Invalid register in MOVE\n", asm_ctx->line_number);
                return ASM_ERROR_INVALID_REGISTER;
            }
            break;
        }
        
        case OP_ADD:
        case OP_SUB:
        case OP_MUL:
        case OP_DIV:
        case OP_MOD: {
            // add r1, r2, r3
            char ops[3][32];
            int op_count = split_operands(operands, ops, 3);
            if (op_count != 3) {
                printf("Error at line %d: %s requires three registers\n", asm_ctx->line_number, mnemonic);
                return ASM_ERROR_INVALID_INSTRUCTION;
            }
            if (!parse_register(ops[0], &instr.reg1) || 
                !parse_register(ops[1], &instr.reg2) || 
                !parse_register(ops[2], &instr.reg3)) {
                printf("Error at line %d: Invalid register in %s\n", asm_ctx->line_number, mnemonic);
                return ASM_ERROR_INVALID_REGISTER;
            }
            break;
        }
        
        case OP_PUSH:
        case OP_POP:
        case OP_PRINT_REG:
        case OP_PRINT_CHAR: {
            // push r1 / pop r1 / print r1 / printc r1
            char ops[1][32];
            int op_count = split_operands(operands, ops, 1);
            if (op_count != 1) {
                printf("Error at line %d: %s requires a register\n", asm_ctx->line_number, mnemonic);
                return ASM_ERROR_INVALID_INSTRUCTION;
            }
            if (!parse_register(ops[0], &instr.reg1)) {
                printf("Error at line %d: Invalid register '%s'\n", asm_ctx->line_number, ops[0]);
                return ASM_ERROR_INVALID_REGISTER;
            }
            break;
        }
        
        case OP_JMP:
        case OP_CALL: {
            // jmp label / call label
            char label_str[64];
            if (sscanf(operands, "%63s", label_str) != 1) {
                printf("Error at line %d: %s requires a label\n", asm_ctx->line_number, mnemonic);
                return ASM_ERROR_INVALID_INSTRUCTION;
            }
            
            // Try to resolve label (will be resolved in second pass)
            if (!asm_find_label(asm_ctx, label_str, &instr.immediate)) {
                // For now, store 0 - will need second pass for forward references
                instr.immediate = 0;
            }
            break;
        }
        
        case OP_JZ:
        case OP_JNZ: {
            // jz r1, label / jnz r1, label
            char reg_str[16], label_str[64];
            if (sscanf(operands, "%15s , %63s", reg_str, label_str) != 2) {
                printf("Error at line %d: %s requires register and label\n", asm_ctx->line_number, mnemonic);
                return ASM_ERROR_INVALID_INSTRUCTION;
            }
            if (!parse_register(reg_str, &instr.reg1)) {
                printf("Error at line %d: Invalid register '%s'\n", asm_ctx->line_number, reg_str);
                return ASM_ERROR_INVALID_REGISTER;
            }
            
            if (!asm_find_label(asm_ctx, label_str, &instr.immediate)) {
                instr.immediate = 0; // Second pass needed
            }
            break;
        }
        
        case OP_CMP: {
            // cmp r1, r2
            char ops[2][32];
            int op_count = split_operands(operands, ops, 2);
            if (op_count != 2) {
                printf("Error at line %d: CMP requires two registers\n", asm_ctx->line_number);
                return ASM_ERROR_INVALID_INSTRUCTION;
            }
            if (!parse_register(ops[0], &instr.reg1) || !parse_register(ops[1], &instr.reg2)) {
                printf("Error at line %d: Invalid register in CMP\n", asm_ctx->line_number);
                return ASM_ERROR_INVALID_REGISTER;
            }
            break;
        }
        
        case OP_JL:
        case OP_JG:
        case OP_JLE:
        case OP_JGE: {
            // jl label / jg label / jle label / jge label
            char label_str[64];
            if (sscanf(operands, "%63s", label_str) != 1) {
                printf("Error at line %d: %s requires a label\n", asm_ctx->line_number, mnemonic);
                return ASM_ERROR_INVALID_INSTRUCTION;
            }
            
            if (!asm_find_label(asm_ctx, label_str, &instr.immediate)) {
                instr.immediate = 0; // Second pass needed
            }
            break;
        }
        
        default:
            printf("Error at line %d: Unhandled opcode in assembler\n", asm_ctx->line_number);
            return ASM_ERROR_INVALID_INSTRUCTION;
    }
    
    return asm_emit_instruction(asm_ctx, &instr);
}

// Assemble from string
asm_result_t asm_assemble_string(assembler_t* asm_ctx, const char* source) {
    if (!asm_ctx || !source) return ASM_ERROR_MEMORY_ALLOCATION;
    
    // Reset assembler state
    asm_ctx->bytecode_size = 0;
    asm_ctx->current_address = 0;
    asm_ctx->line_number = 0;
    
    // Free existing labels
    label_t* current = asm_ctx->labels;
    while (current) {
        label_t* next = current->next;
        free(current);
        current = next;
    }
    asm_ctx->labels = NULL;
    
    // Process line by line without modifying original string
    const char* line_start = source;
    while (*line_start) {
        // Find end of current line
        const char* line_end = line_start;
        while (*line_end && *line_end != '\n' && *line_end != '\r') {
            line_end++;
        }
        
        // Extract line into buffer
        size_t line_length = line_end - line_start;
        if (line_length > 0) {
            char line_buffer[512];
            if (line_length >= sizeof(line_buffer)) {
                line_length = sizeof(line_buffer) - 1;
            }
            memcpy(line_buffer, line_start, line_length);
            line_buffer[line_length] = '\0';
            
            asm_ctx->line_number++;
            asm_result_t result = asm_parse_line(asm_ctx, line_buffer);
            if (result != ASM_OK) {
                return result;
            }
        }
        
        // Move to next line
        line_start = line_end;
        if (*line_start == '\r') line_start++;
        if (*line_start == '\n') line_start++;
    }
    
    return ASM_OK;
}

// Assemble from file
asm_result_t asm_assemble_file(assembler_t* asm_ctx, const char* filename) {
    FILE* file = fopen(filename, "r");
    if (!file) {
        printf("Error: Could not open file '%s'\n", filename);
        return ASM_ERROR_FILE_IO;
    }
    
    // Read entire file
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);
    
    char* buffer = (char*)malloc(size + 1);
    if (!buffer) {
        fclose(file);
        return ASM_ERROR_MEMORY_ALLOCATION;
    }
    
    size_t bytes_read = fread(buffer, 1, size, file);
    buffer[bytes_read] = '\0';
    fclose(file);
    
    asm_result_t result = asm_assemble_string(asm_ctx, buffer);
    free(buffer);
    
    return result;
}

// Write bytecode to file
asm_result_t asm_write_output(assembler_t* asm_ctx, const char* filename) {
    if (!asm_ctx || !filename) return ASM_ERROR_MEMORY_ALLOCATION;
    
    FILE* file = fopen(filename, "wb");
    if (!file) {
        printf("Error: Could not create output file '%s'\n", filename);
        return ASM_ERROR_FILE_IO;
    }
    
    size_t bytes_written = fwrite(asm_ctx->bytecode, 1, asm_ctx->bytecode_size, file);
    fclose(file);
    
    if (bytes_written != asm_ctx->bytecode_size) {
        return ASM_ERROR_FILE_IO;
    }
    
    return ASM_OK;
}

// Convert error to string
const char* asm_error_to_string(asm_result_t error) {
    switch (error) {
        case ASM_OK: return "OK";
        case ASM_ERROR_INVALID_INSTRUCTION: return "Invalid instruction";
        case ASM_ERROR_INVALID_REGISTER: return "Invalid register";
        case ASM_ERROR_INVALID_IMMEDIATE: return "Invalid immediate value";
        case ASM_ERROR_LABEL_NOT_FOUND: return "Label not found";
        case ASM_ERROR_MEMORY_ALLOCATION: return "Memory allocation error";
        case ASM_ERROR_FILE_IO: return "File I/O error";
        default: return "Unknown error";
    }
}