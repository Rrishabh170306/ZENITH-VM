; Function call test program
; Calculates factorial of 5

main:
    load r0, 5      ; Number to calculate factorial of
    push r0         ; Push argument
    call factorial  ; Call factorial function
    pop r1          ; Get result
    print r1        ; Print result
    halt            ; Stop execution

factorial:
    pop r0          ; Get argument (n)
    load r1, 1      ; Load 1 for comparison and result
    
    cmp r0, r1      ; Compare n with 1
    jle base_case   ; If n <= 1, return 1
    
    ; Recursive case: n * factorial(n-1)
    push r0         ; Save n
    sub r2, r0, r1  ; r2 = n - 1
    push r2         ; Push n-1
    call factorial  ; Call factorial(n-1)
    pop r2          ; Get factorial(n-1)
    pop r0          ; Restore n
    mul r3, r0, r2  ; r3 = n * factorial(n-1)
    push r3         ; Push result
    ret             ; Return

base_case:
    push r1         ; Push 1 as result
    ret             ; Return