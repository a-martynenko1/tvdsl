# HW2 Parser — Funny Language (LL(1))

## Сборка (Windows / VSCode + MinGW)

```bash
gcc -std=c11 -Wall -Wextra -O2 -o funny.exe lexer.c ast.c parser.c main.c