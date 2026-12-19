# TP3 — Analizador sintáctico con Bison

Reconocimiento de estructuras sintácticas de C usando **Flex** (`src/scanner.l`) y **Bison** (`src/parser.y`), con reporte de errores léxicos y sintácticos (`src/general.c`, `src/general.h`).

- **Estándar:** GNU C11 (`-std=gnu11`)
- **Herramientas:** `gcc`, `make`, `flex`, `bison`
- **Compilar y correr tests:**

```bash
cd TP3
make all
./bin/tp3 archivo.i
bash tests/run_testsuite.sh bin/tp3
```
