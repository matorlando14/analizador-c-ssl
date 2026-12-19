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


/* Error léxico: token no reconocido registrado por el scanner */
typedef struct ErrorLexico {
    int               linea;
    int               columna;
    char             *token;          /* texto del token no reconocido */
    struct ErrorLexico *siguiente;
} ErrorLexico;

/* Error sintáctico: fragmento recuperado por la regla 'error' de Bison */
typedef struct ErrorSintactico {
    int                    linea;
    char                  *fragmento;   /* texto recuperado hasta ';' o '\n' */
    struct ErrorSintactico *siguiente;
} ErrorSintactico;


void registrarErrorLexico(int linea, int columna, const char *token);
void registrarErrorSintactico(int linea, const char *fragmento);


void imprimirErroresSintacticos(void);
void imprimirErroresLexicos(void);

void liberarErrores(void);



/* Cadena no reconocida léxicamente (acumulada por el scanner) */
typedef struct CadenaNoReconocida {
    char *texto;
    int linea;
    int columna;
    struct CadenaNoReconocida *siguiente;
} CadenaNoReconocida;

/* Acumula cada lexema para poder reconstruir la estructura en curso */
void acumularTextoEstructura(const char *lexema);
void acumularTextoEstructuraConUbicacion(const char *lexema, int linea);
void descartarUltimoTokenEstructura(void);

/* Indica si hay un error sintáctico todavía sin recuperar */
int hayErrorSintacticoPendiente(void);

/* Registra la línea del error informado por yyerror */
void marcarErrorSintactico(int linea);

/* Guarda la estructura inválida acumulada como ErrorSintactico y resetea */
void registrarEstructuraInvalida(void);

/* Gestión de cadenas no reconocidas léxicamente */
void iniciarCadenaNoReconocida(const char *texto, int linea, int columna);
void continuarCadenaNoReconocida(const char *texto);
void finalizarCadenaNoReconocida(void);
void imprimirCadenasNoReconocidas(void);
void liberarCadenasNoReconocidas(void);

#endif