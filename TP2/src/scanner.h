#ifndef SCANNER_H
#define SCANNER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* Seguimiento de posición */
extern int yylinea;
extern int yycolumna;

/* Macro de debug */
#ifdef DEBUG
#  define DBG(fmt, ...) fprintf(stderr, "[DBG] línea %d, col %d: " fmt "\n", \
                                yylinea, yycolumna, ##__VA_ARGS__)
#else
#  define DBG(fmt, ...)
#endif

/* Estructuras de datos para almacenar los tokens reconocidos */

/* Constantes Decimales */
typedef struct { 
    char *text; 
    long valor; 
} DecimalConst;

/* Constantes Octales y Hexadecimales */
typedef struct { 
    char *original_text; 
    long decimal_value; 
} NonDecimalConst;

/* Constantes Reales */
typedef struct {
    char *original_text;
    double parte_entera;
    double mantisa;
} RealConst;

/* Constantes Caracter */
typedef struct {
    char *original_text;
} CharConst;

typedef struct {
    char *text; 
    int len; 
    int order;
} Str;

/* Cadenas No Reconocidas (Errores Léxicos) */
typedef struct {
    char *text;
    int linea;
    int columna;
} NonReco;

/* Identificadores */
typedef struct {
    char *nombre;
    int contador;
} Identificador;

extern Identificador *id_list;
extern size_t id_n, id_cap;

/*Palabras Reservadas*/
typedef enum {
    CLASE_ALMACENAMIENTO,
    ESPECIFICADOR_TIPO,
    CALIFICADOR_TIPO,
    STRUCT_UNION,
    ENUMERACION,
    ETIQUETA,
    SELECCION,
    ITERACION,
    SALTO,
    UNARIO
}CategoriaReservada; 

typedef struct { 
    char *palabra;
    CategoriaReservada categoria;
    int linea;
    int columna;
} Reservada; 

extern Reservada *reservadas; 
extern size_t reservadas_n, reservadas_cap;

/* Funciones de recolección */
void add_decimal(const char *s);
void add_octal(const char *s);
void add_hexadecimal(const char *s);
void add_string(const char *s);
void agregar_real(const char *s, double parte_entera, double mantisa);
void agregar_char(const char *s);
void add_nonreco(const char *s, int linea, int col);
void add_identificador(const char *s);
void add_reservada(const char *palabra, CategoriaReservada categoria, int linea, int columana);
void add_operador_o_puntuacion(const char *s);

/* Funciones para imprimir */
void imprimir_listas(void);
void imprimir_identificadores(void);
void imprimir_no_reconocidos(void);
void imprimir_reservadas(void);
void imprimir_cadenas(void);
void imprimir_operadores_y_puntuacion(void);

/* Funciones extras */
int cmp_identificador(const void *a, const void *b);
int cmp_str(const void *a, const void *b);

/* Operadores y caracteres de puntuacion */
typedef struct {
    char *simbolo;
    int contador;
} Simbolo;

extern Simbolo *s_list;
extern size_t s_n, s_cap;

#endif /* SCANNER_H */

