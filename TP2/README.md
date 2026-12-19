# TP2 — Analizador léxico con Flex

Reconocimiento de categorías léxicas de C mediante **Flex** (`src/scanner.l`, `src/scanner.c`, `src/scanner.h`).

- **Estándar:** GNU C11 (`-std=gnu11`)
- **Herramientas:** `gcc`, `make`, `flex`
- **Compilar y correr tests:**

```bash
cd TP2
make all
./bin/tp2 archivo.i
bash tests/run_testsuite.sh bin/tp2
```
