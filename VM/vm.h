#ifndef VM_H
#define VM_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

// VM Configuration
#define VM_MEMORY_SIZE    65536  // 64KB memory
#define VM_STACK_SIZE     1024   // Stack size
#define VM_NUM_REGISTERS  16     // Number of general-purpose registers

// VM Result codes
typedef enum {
    VM_OK,
    VM_ERROR_INVALID_OPCODE,
    VM_ERROR_STACK_OVERFLOW,
    VM_ERROR_STACK_UNDERFLOW,
    VM_ERROR_MEMORY_OUT_OF_BOUNDS,
    VM_ERROR_DIVISION_BY_ZERO,
    VM_ERROR_HALT
} vm_result_t;

// Instruction opcodes
typedef enum {
    OP_NOP = 0x00,      // No operation
    OP_HALT = 0x01,     // Halt execution
    
    // Arithmetic operations
    OP_ADD = 0x10,      // Add
    OP_SUB = 0x11,      // Subtract
    OP_MUL = 0x12,      // Multiply
    OP_DIV = 0x13,      // Divide
    OP_MOD = 0x14,      // Modulo
    
    // Data movement
    OP_LOAD_IMM = 0x20, // Load immediate value to register
    OP_LOAD_MEM = 0x21, // Load from memory to register
    OP_STORE = 0x22,    // Store register to memory
    OP_MOVE = 0x23,     // Move register to register
    
    // Stack operations
    OP_PUSH = 0x30,     // Push register to stack
    OP_POP = 0x31,      // Pop from stack to register
    
    // Control flow
    OP_JMP = 0x40,      // Unconditional jump
    OP_JZ = 0x41,       // Jump if zero
    OP_JNZ = 0x42,      // Jump if not zero
    OP_CALL = 0x43,     // Call subroutine
    OP_RET = 0x44,      // Return from subroutine
    
    // Comparison
    OP_CMP = 0x50,      // Compare registers
    OP_JL = 0x51,       // Jump if less
    OP_JG = 0x52,       // Jump if greater
    OP_JLE = 0x53,      // Jump if less or equal
    OP_JGE = 0x54,      // Jump if greater or equal
    
    // I/O operations
    OP_PRINT_REG = 0x60,// Print register value
    OP_PRINT_CHAR = 0x61,// Print character from register
} opcode_t;

// Instruction format
typedef struct {
    uint8_t opcode;     // Operation code
    uint8_t reg1;       // First register operand
    uint8_t reg2;       // Second register operand  
    uint8_t reg3;       // Third register operand (for 3-operand instructions)
    uint32_t immediate; // Immediate value
} instruction_t;

// VM State
typedef struct {
    // Registers
    int32_t registers[VM_NUM_REGISTERS];
    
    // Special registers
    uint32_t pc;        // Program counter
    uint32_t sp;        // Stack pointer
    int32_t flags;      // Flags register (for comparisons)
    
    // Memory
    uint8_t memory[VM_MEMORY_SIZE];
    
    // Stack
    int32_t stack[VM_STACK_SIZE];
    
    // VM state
    bool running;
    vm_result_t last_error;
} vm_t;

// Function declarations
vm_t* vm_create(void);
void vm_destroy(vm_t* vm);
void vm_reset(vm_t* vm);
vm_result_t vm_load_program(vm_t* vm, const uint8_t* program, size_t size);
vm_result_t vm_step(vm_t* vm);
vm_result_t vm_run(vm_t* vm);
void vm_dump_state(const vm_t* vm);
void vm_dump_memory(const vm_t* vm, uint32_t start, uint32_t end);

// Instruction utilities
instruction_t vm_decode_instruction(const uint8_t* bytecode, uint32_t offset);
void vm_encode_instruction(uint8_t* bytecode, uint32_t offset, const instruction_t* instr);

#endif // VM_H