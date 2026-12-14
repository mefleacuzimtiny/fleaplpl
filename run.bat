@echo off
setlocal

rem Work in the folder that holds this file
cd /d "%~dp0"

set "PATH=C:\Users\MeFlea\Downloads\Extracted\RedPanda-CPP\mingw64\bin;%PATH%"

echo Compiling...
gcc -std=c99 -Wall -Wextra tokenizer.c lexer.c tokenio.c -o tokenizer.exe
if errorlevel 1 (
    echo.
    echo Building the tokenizer failed.
    pause
    exit /b 1
)
gcc -std=c99 -Wall -Wextra main.c tokenio.c parser.c ast.c semantic.c codegen.c -o compiler.exe
if errorlevel 1 (
    echo.
    echo Building the compiler failed.
    pause
    exit /b 1
)

echo Running on sample.txt...
echo.
tokenizer.exe sample.txt tokens.txt
if errorlevel 1 (
    echo.
    echo The tokenizer reported an error.
    pause
    exit /b 1
)
compiler.exe tokens.txt output.asm
if errorlevel 1 (
    echo.
    echo The compiler reported an error.
    pause
    exit /b 1
)

pause
