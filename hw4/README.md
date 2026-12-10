# HW4 — IR, CFG, оптимизации, раскраска

## Формат IR
- Одна инструкция — один результат и не более одного оператора/перехода.
- Временные: t1, t2, …; метки: L1, L2, …
- Классы инструкций: copy, binop, unop, cond, goto, label, call, return.
- Операнды: temp, переменная, константа, метка.

## Флаги оптимизаций
- `--opt=const` — константная свёртка и распространение
- `--opt=algebraic` — алгебраические упрощения
- `--opt=dce` — удаление мёртвого кода
- `--opt=cse` — общие подвыражения
По умолчанию оптимизации выключены.

## Пример запуска
./hw4.exe tests/f.src --opt=const,algebraic,dce --K 3 --dump-ir out/ir.txt --dump-ir-opt out/ir_opt.txt --cfg-dot out/cfg.dot --igraph-dot out/ig.dot
# HW4. Промежуточное представление и базовые оптимизации

## Сборка
gcc -std=c11 -Wall -Wextra -O2 -Iinclude -o hw4.exe src/main.c src/ast.c src/ir.c src/cfg.c src/opt.c src/liveness.c src/color.c

## Запуск
.\hw4.exe <путь_к_файлу.src> [флаги]

## Флаги
- `--opt=const` — константная свёртка и распространение
- `--opt=algebraic` — алгебраические упрощения
- `--opt=dce` — удаление мёртвого кода
- `--opt=cse` — общие подвыражения
- `--K <число>` — количество регистров для жадной раскраски (по умолчанию 8)
- `--dump-ir <файл>` — сохранить исходный IR
- `--dump-ir-opt <файл>` — сохранить оптимизированный IR
- `--cfg-dot <файл>` — сохранить CFG в формате DOT
- `--igraph-dot <файл>` — сохранить граф конфликтов в формате DOT

## Формат IR (Контракт с кодогеном)
Одна инструкция — один результат. Используются временные переменные (`t1`, `t2`), метки (`L1`, `L2`).
Классы инструкций:
1. `copy`: `dst = src`
2. `binop`: `dst = src1 <op> src2` (op: +, -, *, /, ==, !=, <, <=, >, >=)
3. `unop`: `dst = -src`
4. `cond`: `if src goto label` (условный переход)
5. `goto`: `goto label` (безусловный переход)
6. `label`: `label:` (точка перехода)
7. `call`: `dst = call func, args`
8. `return`: `return src`

## Пример запуска
```powershell
.\hw4.exe tests\f.src --opt=const,algebraic,dce --K 3 --dump-ir out\ir_raw.txt --dump-ir-opt out\ir_opt.txt --cfg-dot out\cfg.dot --igraph-dot out\ig.dot