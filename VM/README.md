# Zenith Virtual Machine

A powerful and elegant virtual machine implementation in C that executes custom bytecode programs.

## Features

- **16 general-purpose registers** (R0-R15)
- **64KB memory space** with byte-addressable memory
- **1024-entry stack** for function calls and temporary storage
- **Comprehensive instruction set** including:
  - Arithmetic operations (ADD, SUB, MUL, DIV, MOD)
  - Data movement (LOAD, STORE, MOVE)
  - Stack operations (PUSH, POP)
  - Control flow (JMP, JZ, JNZ, CALL, RET)
  - Comparison and conditional jumps (CMP, JL, JG, JLE, JGE)
  - I/O operations (PRINT, PRINTC)
- **Built-in assembler** to convert assembly code to bytecode
- **Debug mode** with step-by-step execution
- **Memory and state inspection** tools

## Architecture

### Registers
- **R0-R15**: General-purpose 32-bit signed integer registers
- **PC**: Program Counter (points to current instruction)
- **SP**: Stack Pointer (points to top of stack)
- **FLAGS**: Comparison result storage

### Memory Layout
- **Program Memory**: Instructions loaded starting at address 0
- **Data Memory**: Available from address (program_size) onwards
- **Stack**: Separate 1024-entry stack for PUSH/POP operations

### Instruction Format
Each instruction is 8 bytes:
```
Byte 0: Opcode
Byte 1: Register 1
Byte 2: Register 2  
Byte 3: Register 3
Bytes 4-7: 32-bit immediate value (little-endian)
```

## Building

```bash
# Build both Zenith VM and assembler
make

# Or build individually
make zenith        # Build just the VM
make zenith-asm    # Build just the assembler

# Debug build
make debug

# Release build  
make release
```

## Usage

### Assembling Programs
```bash
# Assemble an assembly file to bytecode
./zenith-asm program.asm program.vm

# Output file is optional (defaults to input.vm)
./zenith-asm program.asm
```

### Running Programs
```bash
# Run a bytecode program
./zenith program.vm

# Run with debug mode (step-by-step)
./zenith -d program.vm

# Run with state dump after execution
./zenith -s program.vm

# Run with memory dump after execution  
./zenith -m program.vm

# Verbose output
./zenith -v program.vm
```

## Assembly Language Syntax

### Instructions

#### Data Movement
```assembly
load r0, 42        ; Load immediate value 42 into r0
loadmem r1, 1000   ; Load value from memory address 1000 into r1
store r0, 1000     ; Store r0 value to memory address 1000
move r1, r0        ; Copy r0 to r1
```

#### Arithmetic
```assembly
add r0, r1, r2     ; r0 = r1 + r2
sub r0, r1, r2     ; r0 = r1 - r2  
mul r0, r1, r2     ; r0 = r1 * r2
div r0, r1, r2     ; r0 = r1 / r2
mod r0, r1, r2     ; r0 = r1 % r2
```

#### Stack Operations
```assembly
push r0            ; Push r0 onto stack
pop r1             ; Pop top of stack into r1
```

#### Control Flow
```assembly
jmp label          ; Unconditional jump to label
jz r0, label       ; Jump to label if r0 == 0
jnz r0, label      ; Jump to label if r0 != 0
call function      ; Call function (pushes return address)
ret                ; Return from function (pops return address)
```

#### Comparison and Conditional Jumps
```assembly
cmp r0, r1         ; Compare r0 and r1 (sets flags)
jl label           ; Jump if r0 < r1 (from last comparison)
jg label           ; Jump if r0 > r1
jle label          ; Jump if r0 <= r1  
jge label          ; Jump if r0 >= r1
```

#### I/O
```assembly
print r0           ; Print r0 as decimal number
printc r0          ; Print r0 as ASCII character
```

#### System
```assembly
nop                ; No operation
halt               ; Stop execution
```

### Labels and Comments
```assembly
main:              ; Label definition
    load r0, 10    ; Comment: load 10 into r0
    ; This is a comment line
```

## Example Programs

### Simple Arithmetic
```assembly
; Calculate 10 + 20 - 5
main:
    load r0, 10
    load r1, 20  
    load r2, 5
    add r3, r0, r1    ; r3 = 30
    sub r4, r3, r2    ; r4 = 25
    print r4          ; Output: 25
    halt
```

### Loop Example
```assembly
; Print numbers 1 to 5
main:
    load r0, 1        ; Counter
    load r1, 5        ; Limit
    
loop:
    print r0          ; Print current number
    load r2, 1
    add r0, r0, r2    ; Increment counter
    cmp r0, r1        ; Compare with limit
    jle loop          ; Loop while counter <= limit
    halt
```

### Function Call Example
```assembly
; Calculate factorial of 5
main:
    load r0, 5
    push r0
    call factorial
    pop r1
    print r1          ; Output: 120
    halt

factorial:
    pop r0            ; Get argument
    load r1, 1
    cmp r0, r1
    jle base_case
    
    push r0           ; Save n
    sub r2, r0, r1    ; n-1
    push r2
    call factorial    ; factorial(n-1)
    pop r2            ; Get result
    pop r0            ; Restore n
    mul r3, r0, r2    ; n * factorial(n-1)
    push r3
    ret

base_case:
    push r1           ; Return 1
    ret
```

## Testing

Several test programs are included:
- `test_arithmetic.asm` - Basic arithmetic operations
- `test_loop.asm` - Loop and conditional jumps
- `test_factorial.asm` - Recursive function calls
- `test_memory.asm` - Memory load/store operations

To run tests:
```bash
make test
```

## Error Handling

The VM provides detailed error reporting:
- **Invalid Opcode**: Unknown instruction encountered
- **Stack Overflow/Underflow**: Stack operation on full/empty stack
- **Memory Out of Bounds**: Access to invalid memory address or register
- **Division by Zero**: Attempt to divide by zero

## Debug Mode

Debug mode allows step-by-step execution:
```bash
./vm -d program.vm
```

Debug commands:
- `s` - Step (execute one instruction)
- `r` - Run (continue execution)
- `d` - Dump VM state (registers, stack)
- `m` - Memory dump (specify address range)
- `q` - Quit debug mode

## License

This project is open source and available under the MIT License.