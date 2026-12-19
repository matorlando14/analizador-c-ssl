#ifndef GENERAL_H
#define GENERAL_H

/* En los archivos de cabecera (header files) (*.h) poner DECLARACIONES (evitar DEFINICIONES) de C, así como directivas de preprocesador */
/* Recordar solamente indicar archivos *.h en las directivas de preprocesador #include, nunca archivos *.c */

#define YYLTYPE YYLTYPE

typedef struct YYLTYPE
{
  int first_line;
  int first_column;
  int last_line;
  int last_column;
} YYLTYPE;

#define INICIO_CONTEO_LINEA 1
#define INICIO_CONTEO_COLUMNA 1

void pausa(void);
void inicializarUbicacion(void);
void reinicializarUbicacion(void);

typedef struct Variable {
    char *nombre;
    char *tipo;
    int linea;
    struct Variable *siguiente;
} Variable;

void agregarVariable(const char *nombre, const char *tipo, int linea);
void imprimirVariables(void);
void liberarVariables(void);

typedef struct Parametro {
    char *nombre;
    char *tipo;
    struct Parametro *siguiente;
} Parametro;

typedef struct Funcion {
    char *nombre;
    char *tipoRetorno;
    char *tipoFuncion;  /* declaracion o definicion */
    int linea;
    Parametro *parametros;
    struct Funcion *siguiente;
} Funcion;

Parametro *crearParametro(const char *nombre, const char *tipo);

void agregarFuncion(const char *nombre,
                    const char *tipoRetorno,
                    const char *tipoFuncion,
                    int linea,
                    Parametro *parametros);

void imprimirFunciones(void);
void liberarFunciones(void);

typedef struct Sentencia {
    char *tipo;
    int linea;
    int columna;
    struct Sentencia *siguiente;
} Sentencia;

void agregarSentencia(const char *tipo, int linea, int columna);
void imprimirSentencias(void);
void liberarSentencias(void);

typedef struct CadenaNoReconocida {
    char *texto;
    int linea;
    int columna;
    struct CadenaNoReconocida *siguiente;
} CadenaNoReconocida;

void agregarCadenaNoReconocida(const char *texto, int linea, int columna);
void iniciarCadenaNoReconocida(const char *texto, int linea, int columna);
void continuarCadenaNoReconocida(const char *texto);
void finalizarCadenaNoReconocida(void);
void imprimirCadenasNoReconocidas(void);
void liberarCadenasNoReconocidas(void);

typedef struct EstructuraInvalida {
    char *texto;
    int linea;
    struct EstructuraInvalida *siguiente;
} EstructuraInvalida;

void acumularTextoEstructura(const char *lexema);
int hayErrorSintacticoPendiente(void);
void marcarErrorSintactico(int linea);
void registrarEstructuraInvalida(void);
void imprimirEstructurasInvalidas(void);
void liberarEstructurasInvalidas(void);

#endif

