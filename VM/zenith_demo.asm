; Zenith VM Demo Program
; Showcases the capabilities of Zenith Virtual Machine

main:
    ; Display a welcome message
    load r0, 87     ; 'W'
    printc r0
    load r0, 101    ; 'e'
    printc r0
    load r0, 108    ; 'l'
    printc r0
    printc r0       ; 'l' again
    load r0, 99     ; 'c'
    printc r0
    load r0, 111    ; 'o'
    printc r0
    load r0, 109    ; 'm'
    printc r0
    load r0, 101    ; 'e'
    printc r0
    load r0, 32     ; ' '
    printc r0
    load r0, 116    ; 't'
    printc r0
    printc r0       ; 't' again
    load r0, 111    ; 'o'
    printc r0
    load r0, 32     ; ' '
    printc r0
    load r0, 90     ; 'Z'
    printc r0
    load r0, 101    ; 'e'
    printc r0
    load r0, 110    ; 'n'
    printc r0
    load r0, 105    ; 'i'
    printc r0
    load r0, 116    ; 't'
    printc r0
    load r0, 104    ; 'h'
    printc r0
    load r0, 33     ; '!'
    printc r0
    load r0, 10     ; '\n'
    printc r0
    
    ; Perform some calculations
    load r1, 42     ; The answer
    load r2, 8      ; A number
    load r3, 3      ; Another number
    
    mul r4, r2, r3  ; 8 * 3 = 24
    add r5, r1, r4  ; 42 + 24 = 66
    
    ; Print the result
    print r5
    load r0, 10     ; '\n'
    printc r0
    
    halt