INCLUDE Irvine32.inc

.data
i SDWORD ?
evens SDWORD ?
odds SDWORD ?

.code
main PROC
    ; i(int) := 1
    mov  i, 1
    
    ; evens(int) := 0
    mov  evens, 0
    
    ; odds(int) := 0
    mov  odds, 0
    
    ; repeatif i <= 15
    while_i_le_15:
        cmp  i, 15
        jg   end_while_i_le_15
        ; if i % 15 == 0
        mov  eax, i
        mov  ebx, 15
        cdq
        idiv ebx
        mov  eax, edx
        cmp  eax, 0
        jne  else_if_i_mod_3_eq_0
            ; show(-15)
            mov  eax, -15
            call WriteInt
            call Crlf
            jmp  end_if_i_mod_15_eq_0
        else_if_i_mod_3_eq_0:
        ; else if i % 3 == 0
        mov  eax, i
        mov  ebx, 3
        cdq
        idiv ebx
        mov  eax, edx
        cmp  eax, 0
        jne  else_if_i_mod_5_eq_0
            ; show(-3)
            mov  eax, -3
            call WriteInt
            call Crlf
            jmp  end_if_i_mod_15_eq_0
        else_if_i_mod_5_eq_0:
        ; else if i % 5 == 0
        mov  eax, i
        mov  ebx, 5
        cdq
        idiv ebx
        mov  eax, edx
        cmp  eax, 0
        jne  otherwise_i_mod_15_eq_0
            ; show(-5)
            mov  eax, -5
            call WriteInt
            call Crlf
            jmp  end_if_i_mod_15_eq_0
        otherwise_i_mod_15_eq_0:
            ; otherwise
            ; show(i)
            mov  eax, i
            call WriteInt
            call Crlf
            ; if i % 2 == 0
            mov  eax, i
            mov  ebx, 2
            cdq
            idiv ebx
            mov  eax, edx
            cmp  eax, 0
            jne  otherwise_i_mod_2_eq_0
                ; evens := evens + 1
                inc  evens
                jmp  end_if_i_mod_2_eq_0
            otherwise_i_mod_2_eq_0:
                ; otherwise
                ; odds := odds + 1
                inc  odds
            end_if_i_mod_2_eq_0:
        end_if_i_mod_15_eq_0:
        ; i := i + 1
        inc  i
        jmp  while_i_le_15
    end_while_i_le_15:
    
    ; show(evens)
    mov  eax, evens
    call WriteInt
    call Crlf
    
    ; show(odds)
    mov  eax, odds
    call WriteInt
    call Crlf
    
    exit
main ENDP
END main
