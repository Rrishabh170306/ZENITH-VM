; Memory operations test
; Demonstrates loading and storing values in memory

main:
    load r0, 42         ; Load value 42
    store r0, 1000      ; Store it at memory address 1000
    
    load r1, 100        ; Load value 100
    store r1, 1004      ; Store it at memory address 1004
    
    loadmem r2, 1000    ; Load value from address 1000
    loadmem r3, 1004    ; Load value from address 1004
    
    add r4, r2, r3      ; Add the loaded values
    print r4            ; Print result (should be 142)
    
    halt                ; Stop execution