; Simple arithmetic test program
; Calculates 10 + 20 - 5 and prints the result

main:
    load r0, 10     ; Load 10 into r0
    load r1, 20     ; Load 20 into r1
    load r2, 5      ; Load 5 into r2
    
    add r3, r0, r1  ; r3 = r0 + r1 (10 + 20 = 30)
    sub r4, r3, r2  ; r4 = r3 - r2 (30 - 5 = 25)
    
    print r4        ; Print the result (should be 25)
    halt            ; Stop execution