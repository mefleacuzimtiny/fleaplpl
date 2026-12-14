; This is the Lexer. It reads a source file and writes a token file for compiler.exe
;
; Usage: lexer.exe [source file] [token file]
;
; If no source file is provided, it asks for one. The output token file defaults to tokens.txt
;
; Each line in the output represents the source line number, followed by the token type, and then the text value of the token:
;  <source line> <TYPE> [text]

INCLUDE Irvine32.inc

SOURCE_MAX = 65536              ; largest source file, in bytes

.data
    defaultOut  BYTE "tokens.txt", 0
    inPath      DWORD ?
    outPath     DWORD OFFSET defaultOut
    inHandle    DWORD ?
    outHandle   DWORD ?

    ; token type names
    t_NUMBER    BYTE "NUMBER", 0
    t_IDENT     BYTE "IDENT", 0
    t_INT       BYTE "INT", 0
    t_REPEATIF  BYTE "REPEATIF", 0
    t_SHOW      BYTE "SHOW", 0
    t_ASSIGN    BYTE "ASSIGN", 0
    t_ARROW     BYTE "ARROW", 0
    t_TILDE     BYTE "TILDE", 0
    t_LPAREN    BYTE "LPAREN", 0
    t_RPAREN    BYTE "RPAREN", 0
    t_LBRACE    BYTE "LBRACE", 0
    t_RBRACE    BYTE "RBRACE", 0
    t_PLUS      BYTE "PLUS", 0
    t_MINUS     BYTE "MINUS", 0
    t_STAR      BYTE "STAR", 0
    t_SLASH     BYTE "SLASH", 0
    t_PERCENT   BYTE "PERCENT", 0
    t_EQ        BYTE "EQ", 0
    t_NE        BYTE "NE", 0
    t_LT        BYTE "LT", 0
    t_GT        BYTE "GT", 0
    t_LE        BYTE "LE", 0
    t_GE        BYTE "GE", 0
    t_NEWLINE   BYTE "NEWLINE", 0
    t_EOF       BYTE "EOF", 0

    ; keywords: text, length, token type
    kwInt       BYTE "int"
    kwRepeatif  BYTE "repeatif"
    kwShow      BYTE "show"

    keywords    DWORD OFFSET kwInt,      3, OFFSET t_INT
                DWORD OFFSET kwRepeatif, 8, OFFSET t_REPEATIF
                DWORD OFFSET kwShow,     4, OFFSET t_SHOW
    KEYWORD_SIZE  = 12
    KEYWORD_COUNT = ($ - keywords) / KEYWORD_SIZE

    ; operators: first char, second char (0 if none), token type
    ; two-character operators must come before one-character ones
    operators   BYTE ':', '='
                DWORD OFFSET t_ASSIGN
                BYTE '=', '>'
                DWORD OFFSET t_ARROW
                BYTE '=', '='
                DWORD OFFSET t_EQ
                BYTE '!', '='
                DWORD OFFSET t_NE
                BYTE '<', '='
                DWORD OFFSET t_LE
                BYTE '>', '='
                DWORD OFFSET t_GE
                BYTE '~', 0
                DWORD OFFSET t_TILDE
                BYTE '(', 0
                DWORD OFFSET t_LPAREN
                BYTE ')', 0
                DWORD OFFSET t_RPAREN
                BYTE '{', 0
                DWORD OFFSET t_LBRACE
                BYTE '}', 0
                DWORD OFFSET t_RBRACE
                BYTE '+', 0
                DWORD OFFSET t_PLUS
                BYTE '-', 0
                DWORD OFFSET t_MINUS
                BYTE '*', 0
                DWORD OFFSET t_STAR
                BYTE '/', 0
                DWORD OFFSET t_SLASH
                BYTE '%', 0
                DWORD OFFSET t_PERCENT
                BYTE '<', 0
                DWORD OFFSET t_LT
                BYTE '>', 0
                DWORD OFFSET t_GT
    OPERATOR_SIZE  = 6
    OPERATOR_COUNT = ($ - operators) / OPERATOR_SIZE

    ; messages ;{
		msgPrompt   BYTE "Source file: ", 0
		msgNoName   BYTE "no source file given", 0
		msgOpen     BYTE "cannot open ", 0
		msgCreate   BYTE "cannot create ", 0
		msgRead     BYTE "cannot read the source file", 0
		msgBig      BYTE "the source file is too large", 0
		msgWrite    BYTE "cannot write the token file", 0
		msgWrote    BYTE "Wrote ", 0
		msgLine     BYTE "line ", 0
		msgBadChar  BYTE ": unexpected character '", 0
		msgBadNum   BYTE ": bad character in number '", 0
		msgQuote    BYTE "'", 0
	;}
.data?
    cmdTail     BYTE 1024 DUP(?)
    userPath    BYTE 260 DUP(?)
    source      BYTE SOURCE_MAX + 2 DUP(?)
    lineBuf     BYTE SOURCE_MAX + 64 DUP(?)

.code
main PROC
    cld                             ; string instructions move forward

    ; command line {
        mov  edx, OFFSET cmdTail
        call GetCommandTail
        jc   ask_for_source         ; butif there are arguments {
            mov  esi, OFFSET cmdTail
            call NextArg
            cmp  eax, 0
            je   ask_for_source     ; butif there is a first argument {
                mov  inPath, eax    ; inPath = first argument
                call NextArg
                cmp  eax, 0
                je   open_source    ; butif there is a second argument {
                    mov  outPath, eax
                    jmp  open_source
				;}
			;}
		;}
    ;}

    ask_for_source: ; else {
        mov  edx, OFFSET msgPrompt
        call WriteString
        
        mov  edx, OFFSET userPath
        mov  ecx, SIZEOF userPath - 1
        call ReadString             ; get number of characters typed
        cmp  eax, 0
        je   no_name ; butif something was typed {
            mov  inPath, OFFSET userPath
            cmp  userPath, '"'      ; dragging a file in adds quotes
            jne  open_source ; butif it starts with a quote {
                inc  inPath  ; skip the opening quote
                cmp  userPath[eax - 1], '"'
                jne  open_source    ; butif ends with a quote {
                    mov  userPath[eax - 1], 0
				;}
			;}
		;} 
    ;}

    open_source: ; read the whole source file {
        mov  edx, inPath
        call OpenInputFile
        cmp  eax, INVALID_HANDLE_VALUE
        je   cannot_open            ; butif file opened {
			mov  inHandle, eax

			mov  edx, OFFSET source
			mov  ecx, SOURCE_MAX
			call ReadFromFile           ; eax = bytes read
			jc   cannot_read            ; butif the read worked {
			cmp  eax, SOURCE_MAX
				jae  too_big ; butif it all fit {
					mov  source[eax], 0 ; null terminate
					mov  eax, inHandle
					call CloseFile
				;}
			;}
		;}
    ;}

    ; create token file {
        mov  edx, outPath
        call CreateOutputFile
        cmp  eax, INVALID_HANDLE_VALUE
        je   cannot_create          ; butif file creatable {
			mov  outHandle, eax
		;}
	;}

    ; tokenize {
    ; esi = next unread character, ebx = line number, ecx = token length
    mov  esi, OFFSET source
    mov  ebx, 1

    next_token: ; while (al != 0) {
        mov  al, [esi]

        ; case table {
            cmp  al, ' '
            je   skip_one
            cmp  al, 9              ; tab
            je   skip_one
            cmp  al, 13             ; carriage return
            je   skip_one
            cmp  al, '#'
            je   skip_comment
            cmp  al, 0
            je   end_of_text        ; break
            cmp  al, 10             ; line feed
            je   new_line
            call IsDigit            ; ZF = 1 if al is a digit
            jz   do_number
            call IsLetter           ; ZF = 1 if al is a letter or _
            jz   do_word
            jmp  do_operator        ; default
        ;}

        ; case bodies {
            skip_one:
                inc  esi
                jmp  next_token     ; continue

            skip_comment: ; repeat {
                inc  esi
                mov  al, [esi]
                cmp  al, 0
                je   next_token
                cmp  al, 10
                je   next_token
                jmp  skip_comment   
           ;} as long as (al != 0 && al != 10)

            new_line:
                mov  edx, OFFSET t_NEWLINE
                mov  ecx, 0         ; no text
                call EmitToken
                inc  esi
                inc  ebx
                jmp  next_token     ; continue

            do_number:
                mov  ecx, 1         ; the first digit is already known
                number_loop: ; while (
                    mov  al, [esi + ecx]
                    call IsDigit
                    jnz  number_end
                ;) repeat {
                    inc  ecx
                    jmp  number_loop
                number_end: ;}

                call IsLetter
                jz   bad_number     ; butif not something like 12ab {
                    mov  edx, OFFSET t_NUMBER
                    jmp  emit_and_advance
                ;}

            do_word:
                mov  ecx, 1         ; the first letter is already known
                identifier_loop: ; while (
                    mov  al, [esi + ecx]
                    call IsLetter
                    jz   identifier_more        ; ||
                    call IsDigit
                    jnz  check_keywords
                identifier_more: ;) repeat {
                    inc  ecx
                    jmp  identifier_loop 
                ;}

                check_keywords:
                    mov  edi, OFFSET keywords   ; edi = current entry
                    mov  ebp, KEYWORD_COUNT     ; ebp = entries left
                keyword_loop: ; for each keyword {
                    cmp  ecx, [edi + 4]
                    jne  keyword_next ; butif same length {
                        push ecx
                        push esi
                        push edi
                        mov  edi, [edi]
                        repe cmpsb ; compare [esi] with the keyword
                        pop  edi
                        pop  esi
                        pop  ecx                ; pop leaves the flags alone
                        jne  keyword_next       ; butif same letters {
                            mov  edx, [edi + 8]
                            jmp  emit_and_advance
						;}
						keyword_next:
					;}
				
                    add  edi, KEYWORD_SIZE
                    dec  ebp
                    jnz  keyword_loop 
				;}

				mov  edx, OFFSET t_IDENT    ; not a keyword
				jmp  emit_and_advance

            do_operator:
                mov  ah, [esi + 1]              ; safe, because al is not the final 0
                mov  edi, OFFSET operators      ; edi = current entry
                mov  ebp, OPERATOR_COUNT        ; ebp = entries left
                operator_loop: ; for each operator {
                    cmp  al, [edi]
                    jne  operator_next          ; butif first char matches {
                        mov  ecx, 1
                        cmp  BYTE PTR [edi + 1], 0
                        je   operator_found     ; one-character operator
                        mov  ecx, 2
                        cmp  ah, [edi + 1]
                        je   operator_found     ; two-character operator
                    operator_next:
                    ;}
                    add  edi, OPERATOR_SIZE
                    dec  ebp
                    jnz  operator_loop 
                ;}

                    jmp  bad_character          ; nothing matched

                operator_found:
                    mov  edx, [edi + 2]         ; edx = type name

            emit_and_advance: ; shared ending
                call EmitToken
                add  esi, ecx                   ; move past the token
                jmp  next_token                 ; continue
        ;}
    ;}

    end_of_text:
        mov  edx, OFFSET t_EOF
        mov  ecx, 0
        call EmitToken

        mov  eax, outHandle
        call CloseFile
        mov  edx, OFFSET msgWrote
        call WriteString
        mov  edx, outPath
        call WriteString
        call Crlf
        INVOKE ExitProcess, 0
    ;} tokenize

    ; errors {
    ; A file left without EOF is rejected by compiler.exe
        bad_number:
            mov  edx, OFFSET msgBadNum  ; al = the offending character
            jmp  lex_error
        bad_character:
            mov  edx, OFFSET msgBadChar
        lex_error:                      ; "line N: ... 'c'"
            push edx
            mov  edx, OFFSET msgLine
            call WriteString
            push eax
            mov  eax, ebx
            call WriteDec
            pop  eax
            pop  edx
            call WriteString
            call WriteChar
            mov  edx, OFFSET msgQuote
            call WriteString
            jmp  failed

        no_name:
            mov  edx, OFFSET msgNoName
            call WriteString
            jmp  failed
        cannot_open:
            mov  edx, OFFSET msgOpen
            call WriteString
            mov  edx, inPath
            call WriteString
            jmp  failed
        cannot_create:
            mov  edx, OFFSET msgCreate
            call WriteString
            mov  edx, outPath
            call WriteString
            jmp  failed
        cannot_read:
            mov  edx, OFFSET msgRead
            call WriteString
            jmp  failed
        too_big:
            mov  edx, OFFSET msgBig
            call WriteString
        failed:
            call Crlf
            INVOKE ExitProcess, 1
    ;}
main ENDP

EmitToken PROC
	; writes one line to the token file
	; ebx = line, edx = type name, esi = text, ecx = length
	; All registers are preserved
	
    pushad
    mov  edi, OFFSET lineBuf        ; edi = next free byte of the line

    push ecx
    push edx
    mov  eax, ebx
    call AppendNumber               ; line number
    pop  edx
    pop  ecx

    mov  al, ' '
    stosb
    copy_type: ; while (
        mov  al, [edx]
        cmp  al, 0
        je   type_done
    ;) repeat {
        stosb
        inc  edx
        jmp  copy_type
    type_done: ;}

    cmp  ecx, 0
    je   end_line                   ; butif the token has text {
        mov  al, ' '
        stosb
        rep  movsb                  ; copy the token's text
    end_line:
    ;}
    
    mov  al, 13
    stosb
    mov  al, 10
    stosb

    mov  ecx, edi
    sub  ecx, OFFSET lineBuf        ; ecx = number of bytes to write
    mov  edx, OFFSET lineBuf
    mov  eax, outHandle
    call WriteToFile                ; eax = bytes written, 0 on failure
    cmp  eax, 0
    jne  written                    ; butif the write failed {
        mov  edx, OFFSET msgWrite
        call WriteString
        call Crlf
        INVOKE ExitProcess, 1
		written:
	;}
	
    popad
    ret
EmitToken ENDP

AppendNumber PROC
	; writes eax in decimal at [edi] and advances edi
	; Changes eax, ecx, edx
	
    push ebx
    mov  ebx, 10
    mov  ecx, 0                     ; ecx = digits produced so far
    split: ; repeat {
        mov  edx, 0
        div  ebx                    ; eax = quotient, edx = remainder
        push edx
        inc  ecx
        cmp  eax, 0
    jne  split ;} aslongas (eax != 0)

    join: ; for each digit {
        pop  eax                    ; digits come off in the right order
        add  al, '0'
        stosb
    loop join ;}

    pop  ebx
    ret
AppendNumber ENDP

IsLetter PROC
	; IsLetter: ZF = 1 if al is a letter or underscore

    cmp  al, '_'
    je   finished ; butif al != '_' {   (ZF is already 1)
        push eax
        or   al, 20h ; upper case becomes lower case
        cmp  al, 'a'
        jb   not_letter
        cmp  al, 'z'
        ja   not_letter ; butif 'a' <= al <= 'z' {
            cmp  eax, eax           ; sets ZF
            pop  eax
            ret
        not_letter:
        ;}
        or   al, 1                  ; clears ZF
        pop  eax
    finished:
    ;}
    ret
IsLetter ENDP

NextArg PROC
	; NextArg: takes the next argument from the command tail at esi
	; Out: eax = the argument (null-terminated), or 0 if none left
    
    skip_spaces: ; while (
        cmp  BYTE PTR [esi], ' '
        jne  first_char
    ;) repeat {
        inc  esi
        jmp  skip_spaces
    first_char: ;}

    mov  eax, 0
    cmp  BYTE PTR [esi], 0
    je   finished                   ; butif there is an argument {
        mov  dl, ' '                ; dl = the character that ends it
        cmp  BYTE PTR [esi], '"'
        jne  start_here ; butif it is quoted {
            mov  dl, '"'
            inc  esi
        start_here:
        ;}
        mov  eax, esi
        scan: ; while (
            cmp  BYTE PTR [esi], 0
            je   finished
            cmp  [esi], dl
            je   cut
        ;) repeat {
            inc  esi
            jmp  scan
        ;}
        cut:
            mov  BYTE PTR [esi], 0  ; null terminate the argument
            inc  esi
    finished:
    ;}
    ret
NextArg ENDP

END main
