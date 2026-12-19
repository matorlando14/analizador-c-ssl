# Analizador de C (TP1–TP4) — Flex, Bison y Tabla de Símbolos

Trabajo práctico integrador grupal de **Sintaxis y Semántica de los Lenguajes** (UTN FRBA, K2101, 2026) desarrollado en **GNU C11**, **Flex** y **Bison**. Implementa de forma incremental las primeras etapas de un compilador de C, desde un autómata finito determinístico hasta un analizador léxico, sintáctico y semántico con tabla de símbolos.

> **Copia de portfolio:** copia limpia del repositorio del **Grupo 5** conservada para portfolio (sin datos personales de los integrantes ni scripts internos de corrección de la cátedra).
>
> **Integrantes del equipo:** Grupo 5 — K2101, UTN FRBA (Ignacio Piccione, Agustín Nuñez Aguirre, Tomás Miron Sastre, Micaela Monzón Rostán, Mateo Santiago Speciali, Matías Orlando, Christian Alberto Forte, Candela Lucía Fava, Juan Andre Flores y Mateo Thibes Pacheco Alonso).
>
> **Mi aporte (Matías Orlando):** en el **TP4 (Integrador)** trabajé junto a Mateo Speciali y Mateo Thibes en el módulo de **control de tipos y declaración de símbolos** (`TP4/src/symtab.h` y `TP4/src/symtab.c`: estructuras de la tabla de símbolos, gestión de memoria, ámbito de parámetros y validaciones semánticas de declaración/redefinición), además de adaptar `parser.y`, `scanner.l` y `general.c`/`general.h`.

## Pipeline del proyecto

```mermaid
flowchart LR
    TP1["TP1: AFD en C (constantes enteras)"]
    TP2["TP2: Scanner léxico (Flex)"]
    TP3["TP3: Parser sintáctico (Bison)"]
    TP4["TP4: Análisis semántico y Tabla de Símbolos"]

    TP1 --> TP2 --> TP3 --> TP4
```

| Etapa | Carpeta | Qué implementa | Estado de tests |
| :--- | :--- | :--- | :--- |
| **TP1** | `TP1/` | AFD en C para constantes enteras decimales, octales y hexadecimales (`main.c`/`main.h`) | 5/5 PASS (100,00% prom.) |
| **TP2** | `TP2/` | Analizador léxico de C con Flex (`scanner.l`, `scanner.c`/`scanner.h`) | 5/5 PASS (100,00% prom.) |
| **TP3** | `TP3/` | Analizador sintáctico de C con Bison (`parser.y`, `scanner.l`, `general.c`/`general.h`) | 5/5 PASS (100,00% prom.) |
| **TP4** | `TP4/` | Integrador: léxico + sintáctico + semántico con tabla de símbolos (`symtab.c`/`symtab.h`) | 4/5 PASS (89,68% prom.)* |

*\* En `TP4`, todas las validaciones de tabla de símbolos, declaración/redefinición y operandos pasan en `test_1` (79,63%), `test_2` (100%), `test_3` (100%) y `test_5` (100%). Las diferencias pendientes en `test_1` y `test_4` (68,75%) corresponden a reglas de asignación (`const` / valor-L), cantidad/tipo de argumentos y retorno `void` asignadas a otros subgrupos.*

## Cómo compilar y ejecutar los tests

Requisitos: `gcc`, `make`, `flex`, `bison` y `bash`.

```bash
# Ejemplo con TP4 (igual para TP1, TP2 y TP3)
cd TP4
make all
./bin/tp4 archivo.i
bash tests/run_testsuite.sh bin/tp4
```

En Windows (MSYS2 / MinGW + Git Bash), el binario generado se llama `bin/tp4.exe`.

## Estructura

```text
.
├── .github/workflows/ci.yml   # Compilación y tests de TP1–TP4 en Ubuntu
├── TP1/                       # AFD de constantes enteras
├── TP2/                       # Scanner léxico (Flex)
├── TP3/                       # Parser sintáctico (Bison)
└── TP4/                       # Analizador integrador + tabla de símbolos
    ├── src/
    │   ├── symtab.h / symtab.c
    │   ├── parser.y
    │   ├── scanner.l
    │   └── general.h / general.c
    ├── tests/
    │   ├── input/
    │   ├── output/expected/
    │   └── run_testsuite.sh
    ├── GNUmakefile
    └── mkframework/           # Framework de Make (con su propia licencia en mkframework/LICENSE)
```

## Licencia y créditos

El framework de compilación `mkframework/` incluye su propia licencia en `TP*/mkframework/LICENSE`. El código de los trabajos prácticos pertenece a los integrantes del **Grupo 5 (SSL K2101, UTN FRBA, 2026)**.
