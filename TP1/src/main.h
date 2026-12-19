#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>

#define CANT_ESTADOS 7
#define CANT_COLUMNAS 6

// ----------------- Definición de los estados y columnas ----------------- 
typedef enum e_Estado {
    Q0,
    Q1,
    Q2,
    Q3,
    Q4,
    Q5,
    ERROR
} e_Estado;

typedef enum e_Columna {
    CERO,
    OCTAL,
    NUM,
    xX,
    HEXA,
    Otro
} e_Columna;

#define ESTADO_INICIAL Q0
#define CENTINELA ','

// ----------------- Declaración de la tabla de transiciones -----------------
e_Estado tabla_transiciones[CANT_ESTADOS][CANT_COLUMNAS];

// ----------------- Declaración de funciones -----------------
e_Columna caracter_a_columna(int c);
void fin_de_cadena(e_Estado estado, FILE *output);
void scanner(FILE *entrada, FILE *salida); // Lee caracter a caracter y aplica la funcion de transición hasta encontrar un centinela o EOF
