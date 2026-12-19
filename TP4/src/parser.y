/* Analizador sintactico de C (subconjunto ANSI C89/C90) - TP4 SSL */

%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "general.h"
#include "symtab.h"

extern int yylex(void);
void yyerror(const char *s);

/* Tipo acumulado por la especificacion de tipo actual */
static TipoSimbolo tipo_actual;

/* Datos de la funcion que se esta analizando */
static TipoSimbolo tipo_retorno_actual;
static int linea_funcion_actual;
static int columna_funcion_actual;

static int contarParametros(Parametro *p) {
    int c = 0;
    while (p) { c++; p = p->siguiente; }
    return c;
}

static void verificarInicializacion(TipoSimbolo tDest, TipoBase tOrig, int linea, int col) {
    if (esNumerico(tDest.base) && esPuntero(tOrig)) {
        char msg[256];
        snprintf(msg, sizeof(msg),
                 "%d:%d: Incompatibilidad de tipos al inicializar el tipo '%s' usando el tipo '%s'",
                 linea, col,
                 tipoBaseStr(tDest.base), tipoBaseStr(tOrig));
        registrarErrorSemantico(linea, col, msg, NULL);
    } else if (esPuntero(tDest.base) && esNumerico(tOrig)) {
        char msg[256];
        snprintf(msg, sizeof(msg),
                 "%d:%d: Incompatibilidad de tipos al inicializar el tipo '%s' usando el tipo '%s'",
                 linea, col,
                 tipoBaseStr(tDest.base), tipoBaseStr(tOrig));
        registrarErrorSemantico(linea, col, msg, NULL);
    }
}
%}

%error-verbose
%locations

%union {
    char        *str_val;
    TipoBase     tipo_base;
    TipoSimbolo  tipo_sim;
    Parametro   *param_lista;
    int          entero;
}

/* Tokens de palabras clave */
%token KW_INT KW_UNSIGNED KW_LONG KW_FLOAT KW_DOUBLE KW_CHAR KW_VOID KW_CONST
%token KW_IF KW_ELSE KW_WHILE KW_DO KW_FOR KW_SWITCH KW_CASE KW_DEFAULT
%token KW_BREAK KW_CONTINUE KW_RETURN

/* Tokens con valor semantico */
%token <str_val>   IDENTIFICADOR
%token <str_val>   LITERAL_CADENA
%token <tipo_base> CONSTANTE_ENTERA
%token <tipo_base> CONSTANTE_FLOTANTE
%token <tipo_base> CONSTANTE_CARACTER

/* Operadores */
%token OP_INC OP_DEC OP_AND OP_OR OP_LEQ OP_GEQ OP_EQ OP_NEQ
%token OP_ASIG_ADD OP_ASIG_SUB OP_ASIG_MUL OP_ASIG_DIV

/* Tipos para no-terminales */
%type <tipo_base> tipo_base_spec tipo_base_no_void
%type <tipo_base> expresion_primaria expresion_postfija expresion_unaria
%type <tipo_base> expresion_multiplicativa expresion_aditiva expresion_relacional
%type <tipo_base> expresion_igualdad expresion_logica_y expresion_logica_o
%type <tipo_base> expresion_asignacion
%type <tipo_sim>  especificador_tipo declarador_tipo especificador_no_void
%type <param_lista> lista_parametros lista_parametros_decl parametro_decl
%type <entero>      lista_argumentos

%start unidad_traduccion

%%

/* 1. Unidad de traduccion */
unidad_traduccion
    : /* vacio */
    | unidad_traduccion definicion_externa
    ;

definicion_externa
    : declaracion_o_definicion_funcion
    | declaracion_variables
    | error ';'     { registrarEstructuraInvalida(); yyerrok; }
    | error '\n'    { registrarEstructuraInvalida(); yyerrok; }
    | error '}'     { registrarEstructuraInvalida(); yyerrok; }
    ;

/* 2. Especificadores de tipo */
especificador_tipo
    : declarador_tipo                   { $$ = $1; tipo_actual = $1; }
    | KW_CONST declarador_tipo          { $$ = $2; $$.esConst = 1; tipo_actual = $$; }
    ;

declarador_tipo
    : tipo_base_spec                    { $$.base = $1; $$.esConst = 0; }
    ;

tipo_base_spec
    : tipo_base_no_void                 { $$ = $1; }
    | KW_VOID                           { $$ = TIPO_VOID; }
    ;

tipo_base_no_void
    : KW_INT                            { $$ = TIPO_INT; }
    | KW_UNSIGNED KW_INT                { $$ = TIPO_UNSIGNED_INT; }
    | KW_UNSIGNED                       { $$ = TIPO_UNSIGNED_INT; }
    | KW_LONG                           { $$ = TIPO_LONG; }
    | KW_UNSIGNED KW_LONG               { $$ = TIPO_UNSIGNED_LONG; }
    | KW_FLOAT                          { $$ = TIPO_FLOAT; }
    | KW_DOUBLE                         { $$ = TIPO_DOUBLE; }
    | KW_CHAR                           { $$ = TIPO_CHAR; }
    ;

especificador_no_void
    : tipo_base_no_void                 { $$.base = $1; $$.esConst = 0; }
    | KW_CONST tipo_base_no_void        { $$.base = $2; $$.esConst = 1; }
    ;

/* 3. Funciones (declaracion o definicion) */
declaracion_o_definicion_funcion
    : especificador_tipo IDENTIFICADOR '(' lista_parametros_decl ')' ';' {
            insertarFuncion($2, $1, $4, contarParametros($4),
                            CAT_FUNCION_DECLARACION,
                            @2.first_line, @2.first_column);
            free($2);
        }
    | especificador_tipo IDENTIFICADOR '(' lista_parametros_decl ')' {
            insertarFuncion($2, $1, $4, contarParametros($4),
                            CAT_FUNCION_DEFINICION,
                            @2.first_line, @2.first_column);
            tipo_retorno_actual = $1;
            linea_funcion_actual = @2.first_line;
            columna_funcion_actual = @2.first_column;
            abrirAmbitoFuncion($4);
            free($2);
        } sentencia_compuesta {
            cerrarAmbitoFuncion();
        }
    ;

/* 4. Parametros de funcion */
lista_parametros_decl
    : /* vacio */                       { $$ = NULL; }
    | KW_VOID                           { $$ = NULL; }
    | lista_parametros                  { $$ = $1; }
    ;

lista_parametros
    : parametro_decl {
            $$ = $1;
        }
    | lista_parametros ',' parametro_decl {
            Parametro *cur = $1;
            while (cur->siguiente) cur = cur->siguiente;
            cur->siguiente = $3;
            $$ = $1;
        }
    ;

parametro_decl
    : especificador_tipo IDENTIFICADOR {
            $$ = crearParametro($2, $1);
            free($2);
        }
    | especificador_no_void {
            $$ = crearParametro(NULL, $1);
        }
    ;

/* 5. Declaracion de variables */
declaracion_variables
    : especificador_tipo lista_declaradores ';'
    ;

lista_declaradores
    : declarador_var
    | lista_declaradores ',' declarador_var
    ;

declarador_var
    : IDENTIFICADOR {
            insertarVariable($1, tipo_actual, @1.first_line, @1.first_column);
            free($1);
        }
    | IDENTIFICADOR '=' expresion_asignacion {
            verificarInicializacion(tipo_actual, $3, @3.first_line, @3.first_column);
            insertarVariable($1, tipo_actual, @1.first_line, @1.first_column);
            free($1);
        }
    ;

/* 6. Sentencias */
lista_sentencias
    : /* vacio */
    | lista_sentencias sentencia
    ;

sentencia
    : declaracion_variables
    | sentencia_expresion
    | sentencia_compuesta
    | sentencia_seleccion
    | sentencia_iteracion
    | sentencia_salto
    | sentencia_etiquetada
    | error ';'     { registrarEstructuraInvalida(); yyerrok; }
    | error '\n'    { registrarEstructuraInvalida(); yyerrok; }
    ;

sentencia_compuesta
    : '{' lista_sentencias '}'
    ;

sentencia_expresion
    : expresion_asignacion ';'
    | ';'
    ;

/* 7. Sentencias de control */
sentencia_seleccion
    : KW_IF '(' expresion_asignacion ')' sentencia
    | KW_IF '(' expresion_asignacion ')' sentencia KW_ELSE sentencia
    | KW_SWITCH '(' expresion_asignacion ')' sentencia_compuesta
    ;

sentencia_iteracion
    : KW_WHILE '(' expresion_asignacion ')' sentencia
    | KW_DO sentencia KW_WHILE '(' expresion_asignacion ')' ';'
    | KW_FOR '(' sentencia_for_init expresion_asignacion_opt ';' expresion_asignacion_opt ')' sentencia
    ;

sentencia_for_init
    : ';'
    | expresion_asignacion ';'
    | especificador_tipo lista_declaradores ';'
    ;

expresion_asignacion_opt
    : /* vacio */
    | expresion_asignacion
    ;

sentencia_salto
    : KW_BREAK ';'
    | KW_CONTINUE ';'
    | KW_RETURN ';' {
        if (tipo_retorno_actual.base != TIPO_VOID) {
            char msg[256];
            char nota[256];

            snprintf(msg, sizeof(msg),
                     "%d:%d: 'return' sin valor en una funcion que no retorna void",
                     @1.first_line, @1.first_column);

            snprintf(nota, sizeof(nota),
                     "Nota: declarado aqui: %d:%d",
                     linea_funcion_actual, columna_funcion_actual);

            registrarErrorSemantico(@1.first_line, @1.first_column,msg, nota);
        }
    }
    | KW_RETURN expresion_asignacion ';' {
        if (tipo_retorno_actual.base != $2 &&
            !(esNumerico(tipo_retorno_actual.base) && esNumerico($2))) {
            char msg[256];

            snprintf(msg, sizeof(msg),
                    "%d:%d: Incompatibilidad de tipos al retornar el tipo '%s' pero se esperaba '%s'",
                    @2.first_line, @2.first_column,
                    tipoBaseStr($2),
                    tipoBaseStr(tipo_retorno_actual.base));

            registrarErrorSemantico(
                @2.first_line, @2.first_column, msg, NULL);
        }
    }
    ;

sentencia_etiquetada
    : KW_CASE expresion_asignacion ':'
    | KW_DEFAULT ':'
    ;

/* 8. Expresiones */
expresion_asignacion
    : expresion_logica_o                        { $$ = $1; }
    | expresion_unaria '=' expresion_asignacion { $$ = $3; }
    | expresion_unaria OP_ASIG_ADD expresion_asignacion { $$ = $3; }
    | expresion_unaria OP_ASIG_SUB expresion_asignacion { $$ = $3; }
    | expresion_unaria OP_ASIG_MUL expresion_asignacion { $$ = $3; }
    | expresion_unaria OP_ASIG_DIV expresion_asignacion { $$ = $3; }
    ;

expresion_logica_o
    : expresion_logica_y                              { $$ = $1; }
    | expresion_logica_o OP_OR expresion_logica_y     { $$ = TIPO_INT; }
    ;

expresion_logica_y
    : expresion_igualdad                              { $$ = $1; }
    | expresion_logica_y OP_AND expresion_igualdad    { $$ = TIPO_INT; }
    ;

expresion_igualdad
    : expresion_relacional                            { $$ = $1; }
    | expresion_igualdad OP_EQ  expresion_relacional  { $$ = TIPO_INT; }
    | expresion_igualdad OP_NEQ expresion_relacional  { $$ = TIPO_INT; }
    ;

expresion_relacional
    : expresion_aditiva                               { $$ = $1; }
    | expresion_relacional '<'  expresion_aditiva     { $$ = TIPO_INT; }
    | expresion_relacional '>'  expresion_aditiva     { $$ = TIPO_INT; }
    | expresion_relacional OP_LEQ expresion_aditiva   { $$ = TIPO_INT; }
    | expresion_relacional OP_GEQ expresion_aditiva   { $$ = TIPO_INT; }
    ;

expresion_aditiva
    : expresion_multiplicativa                              { $$ = $1; }
    | expresion_aditiva '+' expresion_multiplicativa        { $$ = $1; }
    | expresion_aditiva '-' expresion_multiplicativa        { $$ = $1; }
    ;

expresion_multiplicativa
    : expresion_unaria                                      { $$ = $1; }
    | expresion_multiplicativa '*' expresion_unaria {
            $$ = verificarMultiplicacion($1, $3, @2.first_line, @2.first_column);
        }
    | expresion_multiplicativa '/' expresion_unaria         { $$ = $1; }
    ;

expresion_unaria
    : expresion_postfija        { $$ = $1; }
    | OP_INC expresion_unaria   { $$ = $2; }
    | OP_DEC expresion_unaria   { $$ = $2; }
    | '-' expresion_unaria      { $$ = $2; }
    | '!' expresion_unaria      { $$ = TIPO_INT; }
    ;

expresion_postfija
    : expresion_primaria            { $$ = $1; }
    | expresion_postfija OP_INC     { $$ = $1; }
    | expresion_postfija OP_DEC     { $$ = $1; }
    | IDENTIFICADOR '(' lista_argumentos ')' {
            EntradaTS *e = buscarSimbolo($1);
            if (!e) {
                char msg[256];
                snprintf(msg, sizeof(msg),
                         "%d:%d: Funcion '%s' sin declarar",
                         @1.first_line, @1.first_column, $1);
                registrarErrorSemantico(@1.first_line, @1.first_column, msg, NULL);
                $$ = TIPO_DESCONOCIDO;
            } else if (e->categoria == CAT_VARIABLE) {
                char msg[256], nota[256];
                snprintf(msg, sizeof(msg),
                         "%d:%d: El objeto invocado '%s' no es una funcion o un puntero a una funcion",
                         @1.first_line, @1.first_column, $1);
                snprintf(nota, sizeof(nota),
                         "Nota: declarado aqui: %d:%d",
                         e->linea, e->columna);
                registrarErrorSemantico(@1.first_line, @1.first_column, msg, nota);
                $$ = TIPO_DESCONOCIDO;
            } else {
                $$ = e->tipo.base;
            }
            free($1);
        }
    ;

expresion_primaria
    : IDENTIFICADOR {
            EntradaTS *e = verificarUsoIdentificador($1, @1.first_line, @1.first_column);
            if (e) {
                if (e->categoria == CAT_FUNCION_DECLARACION || e->categoria == CAT_FUNCION_DEFINICION) {
                    $$ = TIPO_FUN_PTR;
                } else {
                    $$ = e->tipo.base;
                }
            } else {
                $$ = TIPO_DESCONOCIDO;
            }
            free($1);
        }
    | CONSTANTE_ENTERA      { $$ = $1; }
    | CONSTANTE_FLOTANTE    { $$ = $1; }
    | CONSTANTE_CARACTER    { $$ = $1; }
    | LITERAL_CADENA        { $$ = TIPO_CHAR_PTR; free($1); }
    | '(' expresion_asignacion ')' { $$ = $2; }
    ;

lista_argumentos
    : /* vacio */                               { $$ = 0; }
    | expresion_asignacion                      { $$ = 1; }
    | lista_argumentos ',' expresion_asignacion { $$ = $1 + 1; }
    ;

%%

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Uso: %s <archivo.i>\n", argv[0]);
        return 1;
    }

    FILE *entrada = fopen(argv[1], "r");
    if (!entrada) {
        perror(argv[1]);
        return 1;
    }

    extern FILE *yyin;
    yyin = entrada;

    inicializarUbicacion();
    inicializarTS();

    yyparse();

    fclose(entrada);

    imprimirVariables();
    imprimirFunciones();
    imprimirErroresSemanticos();
    imprimirErroresSintacticos();
    imprimirErroresLexicos();

    destruirTS();
    liberarErrores();

    return 0;
}

void yyerror(const char *s) {
    (void)s;
    marcarErrorSintactico(yylloc.first_line);
}