; Loop test program
; Prints numbers from 1 to 5

main:
    load r0, 1      ; Counter
    load r1, 5      ; Limit
    
loop:
    print r0        ; Print current number
    load r2, 10     ; Load newline character
    printc r2       ; Print newline
    
    load r2, 1      ; Load 1 for increment
    add r0, r0, r2  ; Increment counter
    
    cmp r0, r1      ; Compare counter with limit
    jle loop        ; Jump if counter <= limit
    
    halt            ; Stop execution