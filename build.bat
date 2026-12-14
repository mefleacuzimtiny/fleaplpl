@echo off
setlocal

rem Work in the folder that holds this file
cd /d "%~dp0"

set "PATH=C:\Users\MeFlea\Downloads\Extracted\RedPanda-CPP\mingw64\bin;%PATH%"
set "FLAGS=-std=c99 -Wall -Wextra -Isrc\common"
set "COMMON=src\common\tokenio.c"

if not exist build mkdir build

echo Building tokenizer.exe...
gcc %FLAGS% src\tokenizer\tokenizer.c src\tokenizer\lexer.c %COMMON% -o build\tokenizer.exe
if errorlevel 1 goto failed

echo Building compiler.exe...
gcc %FLAGS% src\compiler\main.c src\compiler\parser.c src\compiler\ast.c src\compiler\semantic.c src\compiler\codegen.c %COMMON% -o build\compiler.exe
if errorlevel 1 goto failed

echo.
echo Done. The executables are in the build folder.
pause
exit /b 0

:failed
echo.
echo Build failed.
pause
exit /b 1
