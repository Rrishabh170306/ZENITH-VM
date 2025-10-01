; Hello World program using ASCII characters
main:
    load r0, 72     ; 'H'
    printc r0
    load r0, 101    ; 'e'
    printc r0
    load r0, 108    ; 'l'
    printc r0
    printc r0       ; 'l' again
    load r0, 111    ; 'o'
    printc r0
    load r0, 32     ; ' ' (space)
    printc r0
    load r0, 87     ; 'W'
    printc r0
    load r0, 111    ; 'o'
    printc r0
    load r0, 114    ; 'r'
    printc r0
    load r0, 108    ; 'l'
    printc r0
    load r0, 100    ; 'd'
    printc r0
    load r0, 33     ; '!'
    printc r0
    load r0, 10     ; '\n' (newline)
    printc r0
    halt