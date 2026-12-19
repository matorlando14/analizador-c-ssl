# TP4 — Analizador léxico, sintáctico y semántico de C

Trabajo práctico integrador en **GNU C11**, **Flex** y **Bison**. Suma la tabla de símbolos (`src/symtab.h`, `src/symtab.c`) y validaciones semánticas de declaración, redefinición y tipos sobre la base del TP3.

- **Estándar:** GNU C11 (`-std=gnu11`)
- **Herramientas:** `gcc`, `make`, `flex`, `bison`
- **Compilar y correr tests:**

```bash
cd TP4
make all
./bin/tp4 archivo.i
bash tests/run_testsuite.sh bin/tp4
```
