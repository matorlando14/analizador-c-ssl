#ifndef SYMTAB_H
#define SYMTAB_H

/* 1. Tipos de dato reconocidos en el lenguaje fuente */


typedef enum {
    TIPO_INT,
    TIPO_UNSIGNED_INT,
    TIPO_LONG,
    TIPO_UNSIGNED_LONG,
    TIPO_FLOAT,
    TIPO_DOUBLE,
    TIPO_CHAR,
    TIPO_VOID,
    TIPO_CHAR_PTR,      /* literales cadena: "..." -> char * */
    TIPO_FUN_PTR,       /* puntero a función (uso interno para errores) */
    TIPO_DESCONOCIDO    /* identificador no declarado o error */
} TipoBase;

/* Modificador const: se almacena como flag separado del tipo base */
#define FLAG_CONST 1

/* 2. Tipo completo de un símbolo  */

typedef struct {
    TipoBase base;
    int      esConst; /* 1 si tiene calificador const, 0 si no */
} TipoSimbolo;

/* 3. Categoría de símbolo */

typedef enum {
    CAT_VARIABLE,
    CAT_FUNCION_DECLARACION, /* prototipo */
    CAT_FUNCION_DEFINICION   /* cuerpo completo */
} CategoriaSymbol;

/* 4. Lista enlazada de parámetros de función */

typedef struct Parametro {
    char             *nombre;  /* puede ser NULL (parámetro sin nombre) */
    TipoSimbolo       tipo;
    struct Parametro *siguiente;
} Parametro;

/* 5. Entrada de la Tabla de Símbolos */

typedef struct EntradaTS {
    char             *nombre;
    CategoriaSymbol   categoria;
    TipoSimbolo       tipo;       /* tipo de retorno si es función */
    int               linea;
    int               columna;

    /* Solo para funciones: lista de parámetros */
    Parametro        *parametros;
    int               numParametros;
    int               estaDefinida;
    int               lineaDefinicion;
    int               colDefinicion;

    struct EntradaTS *siguiente;  /* lista enlazada simple en la TS */
} EntradaTS;

/* 6. Nodo de error semántico */

typedef struct ErrorSemantico {
    int                  linea;
    int                  columna;
    char                *mensaje;          /* línea principal del error */
    char                *nota;             /* línea "Nota: ..." opcional */
    struct ErrorSemantico *siguiente;
} ErrorSemantico;

/*  7. API pública de la Tabla de Símbolos */

/* Inicializa / destruye la TS */
void      inicializarTS(void);
void      destruirTS(void);

/* Gestión de símbolos */

EntradaTS *insertarVariable(const char *nombre, TipoSimbolo tipo,
                            int linea, int columna);


EntradaTS *insertarFuncion(const char *nombre, TipoSimbolo tipoRetorno,
                           Parametro *parametros, int numParametros,
                           CategoriaSymbol categoria,
                           int linea, int columna);

EntradaTS *buscarSimbolo(const char *nombre);


void       abrirAmbitoFuncion(Parametro *params);
void       cerrarAmbitoFuncion(void);


EntradaTS *verificarUsoIdentificador(const char *nombre, int linea, int columna);


TipoBase verificarMultiplicacion(TipoBase izq, TipoBase der,
                                 int linea, int columna);


void registrarErrorSemantico(int linea, int columna,
                             const char *mensaje, const char *nota);



void imprimirVariables(void);
void imprimirFunciones(void);
void imprimirErroresSemanticos(void);

/** Convierte un TipoBase a la cadena legible (ej: "unsigned int"). */
const char *tipoBaseStr(TipoBase t);

/** Genera la cadena del tipo completo incluyendo const (ej: "const float"). */
const char *tipoCompletoStr(TipoSimbolo t);

/** Genera la firma completa de la función (ej: "int(int, float)"). */
char *firmaFuncionStr(TipoSimbolo retorno, Parametro *params, int numParams);

/** Compara dos TipoSimbolo. Retorna 1 si son iguales, 0 si no. */
int tiposIguales(TipoSimbolo a, TipoSimbolo b);

/** Compara dos listas de parámetros. Retorna 1 si son iguales. */
int parametrosIguales(Parametro *a, int na, Parametro *b, int nb);

/** Construye un Parametro en memoria dinámica. */
Parametro *crearParametro(const char *nombre, TipoSimbolo tipo);

/** Agrega un parámetro al final de una lista. Actualiza *cabeza y *count. */
void agregarParametro(Parametro **cabeza, int *count, Parametro *nuevo);

/** Libera una lista de parámetros. */
void liberarParametros(Parametro *cabeza);

/** Comprueba si tipoBase es numérico (int, float, long, etc.). */
int esNumerico(TipoBase t);

/** Comprueba si tipoBase es un puntero/cadena (char *, puntero a función). */
int esPuntero(TipoBase t);

#endif /* SYMTAB_H */
