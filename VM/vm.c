#include "vm.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Create a new VM instance
vm_t* vm_create(void) {
    vm_t* vm = (vm_t*)malloc(sizeof(vm_t));
    if (!vm) {
        return NULL;
    }
    vm_reset(vm);
    return vm;
}

// Destroy VM instance
void vm_destroy(vm_t* vm) {
    if (vm) {
        free(vm);
    }
}

// Reset VM to initial state
void vm_reset(vm_t* vm) {
    if (!vm) return;
    
    // Clear registers
    memset(vm->registers, 0, sizeof(vm->registers));
    
    // Reset special registers
    vm->pc = 0;
    vm->sp = 0;
    vm->flags = 0;
    
    // Clear memory and stack
    memset(vm->memory, 0, sizeof(vm->memory));
    memset(vm->stack, 0, sizeof(vm->stack));
    
    // Set initial state
    vm->running = false;
    vm->last_error = VM_OK;
}

// Load program into VM memory
vm_result_t vm_load_program(vm_t* vm, const uint8_t* program, size_t size) {
    if (!vm || !program) {
        return VM_ERROR_MEMORY_OUT_OF_BOUNDS;
    }
    
    if (size > VM_MEMORY_SIZE) {
        return VM_ERROR_MEMORY_OUT_OF_BOUNDS;
    }
    
    memcpy(vm->memory, program, size);
    vm->pc = 0;
    vm->running = true;
    vm->last_error = VM_OK;
    
    return VM_OK;
}

// Decode instruction from bytecode
instruction_t vm_decode_instruction(const uint8_t* bytecode, uint32_t offset) {
    instruction_t instr = {0};
    
    if (bytecode) {
        instr.opcode = bytecode[offset];
        instr.reg1 = bytecode[offset + 1];
        instr.reg2 = bytecode[offset + 2];
        instr.reg3 = bytecode[offset + 3];
        
        // Immediate value is stored in little-endian format
        instr.immediate = ((uint32_t)bytecode[offset + 4]) |
                         ((uint32_t)bytecode[offset + 5] << 8) |
                         ((uint32_t)bytecode[offset + 6] << 16) |
                         ((uint32_t)bytecode[offset + 7] << 24);
    }
    
    return instr;
}

// Encode instruction to bytecode
void vm_encode_instruction(uint8_t* bytecode, uint32_t offset, const instruction_t* instr) {
    if (!bytecode || !instr) return;
    
    bytecode[offset] = instr->opcode;
    bytecode[offset + 1] = instr->reg1;
    bytecode[offset + 2] = instr->reg2;
    bytecode[offset + 3] = instr->reg3;
    
    // Store immediate value in little-endian format
    bytecode[offset + 4] = (uint8_t)(instr->immediate & 0xFF);
    bytecode[offset + 5] = (uint8_t)((instr->immediate >> 8) & 0xFF);
    bytecode[offset + 6] = (uint8_t)((instr->immediate >> 16) & 0xFF);
    bytecode[offset + 7] = (uint8_t)((instr->immediate >> 24) & 0xFF);
}

// Stack operations
static vm_result_t vm_push(vm_t* vm, int32_t value) {
    if (vm->sp >= VM_STACK_SIZE) {
        return VM_ERROR_STACK_OVERFLOW;
    }
    vm->stack[vm->sp++] = value;
    return VM_OK;
}

static vm_result_t vm_pop(vm_t* vm, int32_t* value) {
    if (vm->sp == 0) {
        return VM_ERROR_STACK_UNDERFLOW;
    }
    *value = vm->stack[--vm->sp];
    return VM_OK;
}

// Execute a single instruction
vm_result_t vm_step(vm_t* vm) {
    if (!vm || !vm->running) {
        return VM_ERROR_HALT;
    }
    
    if (vm->pc >= VM_MEMORY_SIZE - 8) {
        vm->running = false;
        return VM_ERROR_MEMORY_OUT_OF_BOUNDS;
    }
    
    instruction_t instr = vm_decode_instruction(vm->memory, vm->pc);
    vm->pc += 8; // Each instruction is 8 bytes
    
    switch (instr.opcode) {
        case OP_NOP:
            break;
            
        case OP_HALT:
            vm->running = false;
            return VM_ERROR_HALT;
            
        case OP_LOAD_IMM:
            if (instr.reg1 >= VM_NUM_REGISTERS) {
                return VM_ERROR_MEMORY_OUT_OF_BOUNDS;
            }
            vm->registers[instr.reg1] = (int32_t)instr.immediate;
            break;
            
        case OP_LOAD_MEM: {
            if (instr.reg1 >= VM_NUM_REGISTERS || instr.immediate >= VM_MEMORY_SIZE - 4) {
                return VM_ERROR_MEMORY_OUT_OF_BOUNDS;
            }
            int32_t value = ((int32_t)vm->memory[instr.immediate]) |
                           ((int32_t)vm->memory[instr.immediate + 1] << 8) |
                           ((int32_t)vm->memory[instr.immediate + 2] << 16) |
                           ((int32_t)vm->memory[instr.immediate + 3] << 24);
            vm->registers[instr.reg1] = value;
            break;
        }
        
        case OP_STORE: {
            if (instr.reg1 >= VM_NUM_REGISTERS || instr.immediate >= VM_MEMORY_SIZE - 4) {
                return VM_ERROR_MEMORY_OUT_OF_BOUNDS;
            }
            int32_t value = vm->registers[instr.reg1];
            vm->memory[instr.immediate] = (uint8_t)(value & 0xFF);
            vm->memory[instr.immediate + 1] = (uint8_t)((value >> 8) & 0xFF);
            vm->memory[instr.immediate + 2] = (uint8_t)((value >> 16) & 0xFF);
            vm->memory[instr.immediate + 3] = (uint8_t)((value >> 24) & 0xFF);
            break;
        }
        
        case OP_MOVE:
            if (instr.reg1 >= VM_NUM_REGISTERS || instr.reg2 >= VM_NUM_REGISTERS) {
                return VM_ERROR_MEMORY_OUT_OF_BOUNDS;
            }
            vm->registers[instr.reg1] = vm->registers[instr.reg2];
            break;
            
        case OP_ADD:
            if (instr.reg1 >= VM_NUM_REGISTERS || instr.reg2 >= VM_NUM_REGISTERS || instr.reg3 >= VM_NUM_REGISTERS) {
                return VM_ERROR_MEMORY_OUT_OF_BOUNDS;
            }
            vm->registers[instr.reg1] = vm->registers[instr.reg2] + vm->registers[instr.reg3];
            break;
            
        case OP_SUB:
            if (instr.reg1 >= VM_NUM_REGISTERS || instr.reg2 >= VM_NUM_REGISTERS || instr.reg3 >= VM_NUM_REGISTERS) {
                return VM_ERROR_MEMORY_OUT_OF_BOUNDS;
            }
            vm->registers[instr.reg1] = vm->registers[instr.reg2] - vm->registers[instr.reg3];
            break;
            
        case OP_MUL:
            if (instr.reg1 >= VM_NUM_REGISTERS || instr.reg2 >= VM_NUM_REGISTERS || instr.reg3 >= VM_NUM_REGISTERS) {
                return VM_ERROR_MEMORY_OUT_OF_BOUNDS;
            }
            vm->registers[instr.reg1] = vm->registers[instr.reg2] * vm->registers[instr.reg3];
            break;
            
        case OP_DIV:
            if (instr.reg1 >= VM_NUM_REGISTERS || instr.reg2 >= VM_NUM_REGISTERS || instr.reg3 >= VM_NUM_REGISTERS) {
                return VM_ERROR_MEMORY_OUT_OF_BOUNDS;
            }
            if (vm->registers[instr.reg3] == 0) {
                return VM_ERROR_DIVISION_BY_ZERO;
            }
            vm->registers[instr.reg1] = vm->registers[instr.reg2] / vm->registers[instr.reg3];
            break;
            
        case OP_MOD:
            if (instr.reg1 >= VM_NUM_REGISTERS || instr.reg2 >= VM_NUM_REGISTERS || instr.reg3 >= VM_NUM_REGISTERS) {
                return VM_ERROR_MEMORY_OUT_OF_BOUNDS;
            }
            if (vm->registers[instr.reg3] == 0) {
                return VM_ERROR_DIVISION_BY_ZERO;
            }
            vm->registers[instr.reg1] = vm->registers[instr.reg2] % vm->registers[instr.reg3];
            break;
            
        case OP_PUSH: {
            if (instr.reg1 >= VM_NUM_REGISTERS) {
                return VM_ERROR_MEMORY_OUT_OF_BOUNDS;
            }
            vm_result_t result = vm_push(vm, vm->registers[instr.reg1]);
            if (result != VM_OK) return result;
            break;
        }
        
        case OP_POP: {
            if (instr.reg1 >= VM_NUM_REGISTERS) {
                return VM_ERROR_MEMORY_OUT_OF_BOUNDS;
            }
            int32_t value;
            vm_result_t result = vm_pop(vm, &value);
            if (result != VM_OK) return result;
            vm->registers[instr.reg1] = value;
            break;
        }
        
        case OP_JMP:
            vm->pc = instr.immediate;
            break;
            
        case OP_JZ:
            if (instr.reg1 >= VM_NUM_REGISTERS) {
                return VM_ERROR_MEMORY_OUT_OF_BOUNDS;
            }
            if (vm->registers[instr.reg1] == 0) {
                vm->pc = instr.immediate;
            }
            break;
            
        case OP_JNZ:
            if (instr.reg1 >= VM_NUM_REGISTERS) {
                return VM_ERROR_MEMORY_OUT_OF_BOUNDS;
            }
            if (vm->registers[instr.reg1] != 0) {
                vm->pc = instr.immediate;
            }
            break;
            
        case OP_CALL: {
            vm_result_t result = vm_push(vm, vm->pc);
            if (result != VM_OK) return result;
            vm->pc = instr.immediate;
            break;
        }
        
        case OP_RET: {
            int32_t return_address;
            vm_result_t result = vm_pop(vm, &return_address);
            if (result != VM_OK) return result;
            vm->pc = (uint32_t)return_address;
            break;
        }
        
        case OP_CMP:
            if (instr.reg1 >= VM_NUM_REGISTERS || instr.reg2 >= VM_NUM_REGISTERS) {
                return VM_ERROR_MEMORY_OUT_OF_BOUNDS;
            }
            vm->flags = vm->registers[instr.reg1] - vm->registers[instr.reg2];
            break;
            
        case OP_JL:
            if (vm->flags < 0) {
                vm->pc = instr.immediate;
            }
            break;
            
        case OP_JG:
            if (vm->flags > 0) {
                vm->pc = instr.immediate;
            }
            break;
            
        case OP_JLE:
            if (vm->flags <= 0) {
                vm->pc = instr.immediate;
            }
            break;
            
        case OP_JGE:
            if (vm->flags >= 0) {
                vm->pc = instr.immediate;
            }
            break;
            
        case OP_PRINT_REG:
            if (instr.reg1 >= VM_NUM_REGISTERS) {
                return VM_ERROR_MEMORY_OUT_OF_BOUNDS;
            }
            printf("%d\n", vm->registers[instr.reg1]);
            break;
            
        case OP_PRINT_CHAR:
            if (instr.reg1 >= VM_NUM_REGISTERS) {
                return VM_ERROR_MEMORY_OUT_OF_BOUNDS;
            }
            printf("%c", (char)vm->registers[instr.reg1]);
            break;
            
        default:
            return VM_ERROR_INVALID_OPCODE;
    }
    
    return VM_OK;
}

// Run VM until halt or error
vm_result_t vm_run(vm_t* vm) {
    if (!vm) return VM_ERROR_MEMORY_OUT_OF_BOUNDS;
    
    vm_result_t result = VM_OK;
    while (vm->running && result == VM_OK) {
        result = vm_step(vm);
    }
    
    vm->last_error = result;
    return result;
}

// Debug: dump VM state
void vm_dump_state(const vm_t* vm) {
    if (!vm) return;
    
    printf("=== VM State ===\n");
    printf("PC: 0x%08X  SP: %d  FLAGS: %d  RUNNING: %s\n",
           vm->pc, vm->sp, vm->flags, vm->running ? "true" : "false");
    
    printf("Registers:\n");
    for (int i = 0; i < VM_NUM_REGISTERS; i++) {
        printf("  R%02d: %10d (0x%08X)\n", i, vm->registers[i], (uint32_t)vm->registers[i]);
    }
    
    printf("Stack (top %d entries):\n", vm->sp > 8 ? 8 : (int)vm->sp);
    for (int i = (int)vm->sp - 1; i >= 0 && i >= (int)vm->sp - 8; i--) {
        printf("  [%d]: %10d (0x%08X)\n", i, vm->stack[i], (uint32_t)vm->stack[i]);
    }
    printf("===============\n");
}

// Debug: dump memory region
void vm_dump_memory(const vm_t* vm, uint32_t start, uint32_t end) {
    if (!vm || start >= VM_MEMORY_SIZE || end >= VM_MEMORY_SIZE || start > end) {
        return;
    }
    
    printf("=== Memory Dump [0x%08X - 0x%08X] ===\n", start, end);
    for (uint32_t addr = start; addr <= end; addr += 16) {
        printf("0x%08X: ", addr);
        
        // Print hex bytes
        for (int i = 0; i < 16 && addr + i <= end; i++) {
            printf("%02X ", vm->memory[addr + i]);
        }
        
        // Pad with spaces if needed
        for (int i = (end - addr + 1) % 16; i < 16 && i > 0; i++) {
            printf("   ");
        }
        
        printf(" | ");
        
        // Print ASCII representation
        for (int i = 0; i < 16 && addr + i <= end; i++) {
            char c = vm->memory[addr + i];
            printf("%c", (c >= 32 && c <= 126) ? c : '.');
        }
        
        printf("\n");
    }
    printf("=====================================\n");
}