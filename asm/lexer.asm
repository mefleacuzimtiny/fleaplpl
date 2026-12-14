; Lexer: reads a source file and writes a token file for compiler.exe
;
;   lexer.exe [source file] [token file]
;
; With no source file it asks for one. The token file defaults to tokens.txt
;
; Each output line is:  <source line> <TYPE> [text]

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

; messages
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

.data?
cmdTail     BYTE 1024 DUP(?)
userPath    BYTE 260 DUP(?)
source      BYTE SOURCE_MAX + 2 DUP(?)
lineBuf     BYTE SOURCE_MAX + 64 DUP(?)

.code
main PROC
    cld                             ; string instructions move forward

    ; ---------- command line ----------
    mov  edx, OFFSET cmdTail
    call GetCommandTail
    jc   ask_for_source             ; no arguments
    mov  esi, OFFSET cmdTail
    call NextArg
    cmp  eax, 0
    je   ask_for_source
    mov  inPath, eax
    call NextArg
    cmp  eax, 0
    je   open_source
    mov  outPath, eax
    jmp  open_source

    ; ---------- ask for the source file ----------
ask_for_source:
    mov  edx, OFFSET msgPrompt
    call WriteString
    mov  edx, OFFSET userPath
    mov  ecx, SIZEOF userPath - 1
    call ReadString                 ; eax = number of characters typed
    cmp  eax, 0
    je   no_name
    mov  inPath, OFFSET userPath
    cmp  userPath, '"'              ; dragging a file in adds quotes
    jne  open_source
    inc  inPath                     ; skip the opening quote
    cmp  userPath[eax - 1], '"'
    jne  open_source
    mov  userPath[eax - 1], 0       ; remove the closing quote

    ; ---------- read the whole source file ----------
open_source:
    mov  edx, inPath
    call OpenInputFile
    cmp  eax, INVALID_HANDLE_VALUE
    je   cannot_open
    mov  inHandle, eax

    mov  edx, OFFSET source
    mov  ecx, SOURCE_MAX
    call ReadFromFile               ; eax = bytes read
    jc   cannot_read
    cmp  eax, SOURCE_MAX
    jae  too_big
    mov  source[eax], 0             ; mark the end of the text
    mov  eax, inHandle
    call CloseFile

    mov  edx, outPath
    call CreateOutputFile
    cmp  eax, INVALID_HANDLE_VALUE
    je   cannot_create
    mov  outHandle, eax

    ; ---------- tokenize ----------
    ; esi = next unread character, ebx = line number, ecx = token length
    mov  esi, OFFSET source
    mov  ebx, 1

next_token:
    mov  al, [esi]

    cmp  al, ' '
    je   skip_one
    cmp  al, 9                      ; tab
    je   skip_one
    cmp  al, 13                     ; carriage return
    je   skip_one
    cmp  al, '#'
    je   skip_comment
    cmp  al, 0
    je   end_of_text
    cmp  al, 10                     ; line feed
    je   new_line
    call IsDigit                    ; ZF = 1 if al is a digit
    jz   do_number
    call IsLetter                   ; ZF = 1 if al is a letter or _
    jz   do_word
    jmp  do_operator

skip_one:
    inc  esi
    jmp  next_token

skip_comment:
    inc  esi
    mov  al, [esi]
    cmp  al, 0
    je   next_token
    cmp  al, 10
    je   next_token
    jmp  skip_comment

new_line:
    mov  edx, OFFSET t_NEWLINE
    mov  ecx, 0                     ; no text
    call EmitToken
    inc  esi
    inc  ebx
    jmp  next_token

do_number:
    mov  ecx, 1
number_loop:
    mov  al, [esi + ecx]
    call IsDigit
    jnz  number_end
    inc  ecx
    jmp  number_loop
number_end:
    call IsLetter                   ; something like 12ab is an error
    jz   bad_number
    mov  edx, OFFSET t_NUMBER
    jmp  emit_and_advance

do_word:
    mov  ecx, 1
identifier_loop:
    mov  al, [esi + ecx]
    call IsLetter
    jz   identifier_more
    call IsDigit
    jnz  check_keywords
identifier_more:
    inc  ecx
    jmp  identifier_loop

check_keywords:
    mov  edi, OFFSET keywords
    mov  ebp, KEYWORD_COUNT
keyword_loop:
    cmp  ecx, [edi + 4]             ; same length?
    jne  keyword_next
    push ecx
    push esi
    push edi
    mov  edi, [edi]                 ; compare [esi] with the keyword
    repe cmpsb
    pop  edi
    pop  esi
    pop  ecx                        ; pop leaves the flags alone
    jne  keyword_next
    mov  edx, [edi + 8]
    jmp  emit_and_advance
keyword_next:
    add  edi, KEYWORD_SIZE
    dec  ebp
    jnz  keyword_loop
    mov  edx, OFFSET t_IDENT
    jmp  emit_and_advance

do_operator:
    mov  ah, [esi + 1]              ; safe, because al is not the final 0
    mov  edi, OFFSET operators
    mov  ebp, OPERATOR_COUNT
operator_loop:
    cmp  al, [edi]
    jne  operator_next
    mov  ecx, 1
    cmp  BYTE PTR [edi + 1], 0      ; one-character operator?
    je   operator_found
    mov  ecx, 2
    cmp  ah, [edi + 1]
    je   operator_found
operator_next:
    add  edi, OPERATOR_SIZE
    dec  ebp
    jnz  operator_loop
    jmp  bad_character

operator_found:
    mov  edx, [edi + 2]

emit_and_advance:
    call EmitToken
    add  esi, ecx
    jmp  next_token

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

    ; ---------- errors ----------
    ; A file left without EOF is rejected by compiler.exe
bad_number:
    mov  edx, OFFSET msgBadNum      ; al = the offending character
    jmp  lex_error
bad_character:
    mov  edx, OFFSET msgBadChar
lex_error:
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
main ENDP

; -------------------------------------------------------------
; EmitToken: writes one line to the token file
; In:  ebx = line, edx = type name, esi = text, ecx = length
; All registers are preserved
; -------------------------------------------------------------
EmitToken PROC
    pushad
    mov  edi, OFFSET lineBuf

    push ecx
    push edx
    mov  eax, ebx
    call AppendNumber
    pop  edx
    pop  ecx

    mov  al, ' '
    stosb
copy_type:
    mov  al, [edx]
    cmp  al, 0
    je   type_done
    stosb
    inc  edx
    jmp  copy_type
type_done:
    cmp  ecx, 0
    je   end_line
    mov  al, ' '
    stosb
    rep  movsb                      ; copy the token's text
end_line:
    mov  al, 13
    stosb
    mov  al, 10
    stosb

    mov  ecx, edi
    sub  ecx, OFFSET lineBuf        ; number of bytes to write
    mov  edx, OFFSET lineBuf
    mov  eax, outHandle
    call WriteToFile                ; eax = bytes written, 0 on failure
    cmp  eax, 0
    jne  written
    mov  edx, OFFSET msgWrite
    call WriteString
    call Crlf
    INVOKE ExitProcess, 1
written:
    popad
    ret
EmitToken ENDP

; -------------------------------------------------------------
; AppendNumber: writes eax in decimal at [edi] and advances edi
; Changes eax, ecx, edx
; -------------------------------------------------------------
AppendNumber PROC
    push ebx
    mov  ebx, 10
    mov  ecx, 0                     ; digit count
split:
    mov  edx, 0
    div  ebx                        ; edx = last digit
    push edx
    inc  ecx
    cmp  eax, 0
    jne  split
join:
    pop  eax
    add  al, '0'
    stosb
    loop join
    pop  ebx
    ret
AppendNumber ENDP

; -------------------------------------------------------------
; IsLetter: ZF = 1 if al is a letter or underscore
; -------------------------------------------------------------
IsLetter PROC
    cmp  al, '_'
    je   finished                   ; ZF is already 1
    push eax
    or   al, 20h                    ; upper case becomes lower case
    cmp  al, 'a'
    jb   not_letter
    cmp  al, 'z'
    ja   not_letter
    cmp  eax, eax                   ; sets ZF
    pop  eax
    ret
not_letter:
    or   al, 1                      ; clears ZF
    pop  eax
finished:
    ret
IsLetter ENDP

; -------------------------------------------------------------
; NextArg: takes the next argument from the command tail at esi
; Out: eax = the argument (null-terminated), or 0 if none left
; -------------------------------------------------------------
NextArg PROC
skip_spaces:
    cmp  BYTE PTR [esi], ' '
    jne  first_char
    inc  esi
    jmp  skip_spaces
first_char:
    mov  eax, 0
    cmp  BYTE PTR [esi], 0
    je   finished
    mov  dl, ' '                    ; the character that ends it
    cmp  BYTE PTR [esi], '"'
    jne  start_here
    mov  dl, '"'
    inc  esi
start_here:
    mov  eax, esi
scan:
    cmp  BYTE PTR [esi], 0
    je   finished
    cmp  [esi], dl
    je   cut
    inc  esi
    jmp  scan
cut:
    mov  BYTE PTR [esi], 0
    inc  esi
finished:
    ret
NextArg ENDP

END main
