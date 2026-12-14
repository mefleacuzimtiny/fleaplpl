# Flea++
This repository contains Flea++. It is a custom programming language for my COAL semester project. It currently implements basic variable assignment, branching, and looping. Plans for functions and function calls are also present but are currently not implemented. Its design philosophy revolves around using a mixture of mathematical/logical notation and English-like keywords to get the best of both worlds without a terse sea of symbols or a long mishmash of words strung together.

## Build Instructions
To run the compiler, you first need to use MASM to assemble `asm/lexer.asm` to `lexer.exe` and then run it on the text file containing the Flea++ source code. To build the compiler, you may use MASM through Visual Studio, https://masm.isas.dev, or through a manual installation of MASM and run `ml.exe` on lexer.asm, and link with the Irvine32 library.

### Dependencies
- Irvine32
- MASM

To compile the Flea++ source code itself, run `lexer.exe` and input the path to the Flea++ .txt file. Then, run `compiler.exe` through the command line on the generated tokens.txt file. 
Note:
- by default, `lexer.exe` outputs to a file called `tokens.txt` unless specified otherwise.
- by default, `lexer.exe` inputs from a file called `sample.txt` unless specified otherwise during the input prompt at runtime.

## Language Design
The design of the language follows a combination of mathematical notation and Enligsh-like syntax. For example, the `if` statements are replaced with implication symbols, i.e. `=>`, and the the `else` statements are replaced with a tilde `~`, which indicates that the condition in the preceeding if statement is false, and therefore the condition that follows is checked if the preceeding if statement was not true. Thus, a sort of "disjoint" branching is done, where there is exclusively either one or more branches followed before converging back into the main branch.

Another example is the assignment notation. Though currently, the equivalence checking symbol `==` consists of two `=` symbols, they can be replaced with just one `=` due to the pseudocode-like assignment notation symbol `:=`, inspired by BNF and Pascal language syntax. It was also chosen as it is the most common pseudocode assignment symbol used in many computing and discrete mathematics textbooks.

On the English side of things, I have chosen to opt for the keyword `repeatif` over `while`, as personally, I always believed `while` to be slightly ambiguous in its mental visualization. In contrast to `while`, `repeatif` provides the notion of the sequential nature of program instructions more clearly; however, both mean the same thing.
![Railroad diagram showing the grammar statements and their possible syntax paths.](doc/railroad_statements.png)

Flea++ follows the classic C-style convention of statements. They are exactly the same in Flea++ as in C.
![Railroad diagram illustrating the grammar expressions used in the railroad notation.](doc/railroad_expressions.png)

The following railroad diagrams define the basic building blocks of the language, the tokens themselves.
![Railroad diagram illustrating the tokens recognized by the grammar.](doc/railroad_tokens.png)

### Example Code
```
# FizzBuzz without strings:  -3 = Fizz, -5 = Buzz, -15 = FizzBuzz
i(int) := 1
evens(int) := 0       # plain numbers that are even
odds(int) := 0        # plain numbers that are odd

repeatif i <= 15 {
    i % 15 == 0 => { show(-15) }
    ~ i % 3 == 0 => { show(-3) }
    ~ i % 5 == 0 => { show(-5) }
    ~ => {
        show(i)
        i % 2 == 0 => { evens := evens + 1 }
        ~ => { odds := odds + 1 }
    }
    i := i + 1
}

show(evens)
show(odds)

```

### Example Lexer Output
After running the lexer on a Flea++ source code file, the following tokens in the `tokens.txt` file are generated from `/example/fizzbuzz.txt` using `lexer.exe`, where each line contains the token's line number in the source code, the token type, and the string value of the token, respectively:
```
1 NEWLINE
2 IDENT i
2 LPAREN (
2 INT int
2 RPAREN )
2 ASSIGN :=
2 NUMBER 1
2 NEWLINE
3 IDENT evens
3 LPAREN (
3 INT int
3 RPAREN )
3 ASSIGN :=
3 NUMBER 0
3 NEWLINE
4 IDENT odds
4 LPAREN (
4 INT int
4 RPAREN )
4 ASSIGN :=
4 NUMBER 0
4 NEWLINE
5 NEWLINE
6 REPEATIF repeatif
6 IDENT i
6 LE <=
6 NUMBER 15
6 LBRACE {
6 NEWLINE
7 IDENT i
7 PERCENT %
7 NUMBER 15
7 EQ ==
7 NUMBER 0
7 ARROW =>
7 LBRACE {
7 SHOW show
7 LPAREN (
7 MINUS -
7 NUMBER 15
7 RPAREN )
7 RBRACE }
7 NEWLINE
8 TILDE ~
8 IDENT i
8 PERCENT %
8 NUMBER 3
8 EQ ==
8 NUMBER 0
8 ARROW =>
8 LBRACE {
8 SHOW show
8 LPAREN (
8 MINUS -
8 NUMBER 3
8 RPAREN )
8 RBRACE }
8 NEWLINE
9 TILDE ~
9 IDENT i
9 PERCENT %
9 NUMBER 5
9 EQ ==
9 NUMBER 0
9 ARROW =>
9 LBRACE {
9 SHOW show
9 LPAREN (
9 MINUS -
9 NUMBER 5
9 RPAREN )
9 RBRACE }
9 NEWLINE
10 TILDE ~
10 ARROW =>
10 LBRACE {
10 NEWLINE
11 SHOW show
11 LPAREN (
11 IDENT i
11 RPAREN )
11 NEWLINE
12 IDENT i
12 PERCENT %
12 NUMBER 2
12 EQ ==
12 NUMBER 0
12 ARROW =>
12 LBRACE {
12 IDENT evens
12 ASSIGN :=
12 IDENT evens
12 PLUS +
12 NUMBER 1
12 RBRACE }
12 NEWLINE
13 TILDE ~
13 ARROW =>
13 LBRACE {
13 IDENT odds
13 ASSIGN :=
13 IDENT odds
13 PLUS +
13 NUMBER 1
13 RBRACE }
13 NEWLINE
14 RBRACE }
14 NEWLINE
15 IDENT i
15 ASSIGN :=
15 IDENT i
15 PLUS +
15 NUMBER 1
15 NEWLINE
16 RBRACE }
16 NEWLINE
17 NEWLINE
18 SHOW show
18 LPAREN (
18 IDENT evens
18 RPAREN )
18 NEWLINE
19 SHOW show
19 LPAREN (
19 IDENT odds
19 RPAREN )
19 EOF
```

### Example Compiler Output
After `tokens.txt` is fed to the compiler, an AST is output to the terminal and a .asm file is produced containing the following MASM + Irvine32 code:
```asm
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
```

## Working
The compiler is divided into three parts: lexer/tokenizer, parser, and codegen. The lexer reads the source code and chunks it into parsable tokens. The tokens (stored in a text file) are then fed into the parser, which generates an Abstract Syntax Tree (or AST). The Code generator then traverses the AST and generates the relevant MASM + Irvine32 assembly code into a file named `output.asm`. Some sample Flea++ programs have been provided in the `/example/` folder.

## FSM
The Lexer uses the Finite State Machine (or FSM) depicted in the diagram below. A separate, purely Next-State-Table-based implementation of the lexer is provided in the source files, and although it is not used, it is compatible and can be swapped outright with the current lexer. However, it is there for experimentation purposes.
![Finite state machine (FSM) diagram illustrating the lexer states and transitions used to recognize input tokens.](doc/lexer_fsm.svg)

## Sequence Diagrams
The generation of the code was written in C. Provided below are some sequence diagrams to help understand the overall behavioral structure of the program itself, the parser as well as the code generator.
![Overview diagram illustrating the overall sequence processing and compilation workflow.](doc/seq_overall.png)
![Sequence code generation diagram showing how parsed sequences are translated into generated code.](doc/seq_codegen.png)
![Sequence parser diagram showing the parsing structure and flow of sequence input.](doc/seq_parser.png)

## Future Work
In the near future, Flea++ is meant to mature in the following ways overtime:
- Implementation of functions and function calls
- Implementation of File I/O keywords
- Implementation of user input
- Implementation of fundamental datatypes (int, float, str, arrays, etc.)
- Implementation of structures and composite datatypes