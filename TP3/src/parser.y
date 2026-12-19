/* Calculadora de notación polaca inversa */

/* Inicio de la seccion de prólogo (declaraciones y definiciones de C y directivas del preprocesador) */
%{
#include <stdio.h>
#include <math.h>

#include "general.h"
#include <stdlib.h>
#include <string.h>
extern FILE *yyin;
	/* Declaración de la funcion yylex del analizador léxico, necesaria para que la funcion yyparse del analizador sintáctico pueda invocarla cada vez que solicite un nuevo token */
extern int yylex(void);
	/* Declaracion de la función yyerror para reportar errores, necesaria para que la función yyparse del analizador sintáctico pueda invocarla para reportar un error */
void yyerror(const char*);

char *tipoActual;

typedef struct NodoDeclarador {
    char *nombre;
    int es_funcion;
    int linea;
    Parametro *parametros;
    struct NodoDeclarador *siguiente;
} NodoDeclarador;

%}
/* Fin de la sección de prólogo (declaraciones y definiciones de C y directivas del preprocesador) */

/* Inicio de la sección de declaraciones de Bison */

	/* Para requerir una versión mínima de Bison para procesar la gramática */
/* %require "2.4.1" */

	/* Para requirle a Bison que describa más detalladamente los mensajes de error al invocar a yyerror */
  /* borramos por que quedo obsoleta */
%error-verbose
	/* Nota: esta directiva (escrita de esta manera) quedó obsoleta a partir de Bison v3.0, siendo reemplazada por la directiva: %define parse.error verbose */

	/* Para activar el seguimiento de las ubicaciones de los tokens (número de linea, número de columna) */
%locations

	/* Para especificar la colección completa de posibles tipos de datos para los valores semánticos */
%union {

    unsigned long unsigned_long_type;
    char *string_type;

   struct {
    char *nombre;
    int es_funcion;
    int linea;
    Parametro *parametros;
} declarador_type;

    struct {
        char *tipo;
        int es_externo;
        int es_estatico;
    } especificador_type;

    Parametro *parametros_type;
    void *lista_declaradores_ptr;

}
        /* */
%token <unsigned_long_type> NUM

/* Operadores de más de un carácter (Mínimos requeridos) */
%token INCREMENTO DECREMENTO
%token MENOR_O_IGUAL MAYOR_O_IGUAL IGUALDAD DESIGUALDAD
%token AND_LOGICO OR_LOGICO
%token ASIGNACION_SUMA ASIGNACION_RESTA ASIGNACION_PRODUCTO ASIGNACION_COCIENTE

/* Identificadores y Constantes (utilizados en expresiones) */
%token <string_type> IDENTIFICADOR
%token <unsigned_long_type> CONSTANTE
%token <string_type> LITERAL_CADENA

%type <declarador_type> declarador
%type <declarador_type> declarador_directo
%type <declarador_type> declarador_init
%type <lista_declaradores_ptr> lista_de_declaradores_init
%type <parametros_type> lista_de_tipos_de_parametros
%type <parametros_type> lista_de_declaraciones_de_parametros
%type <parametros_type> declaracion_de_parametro
%type <especificador_type> especificadores_de_declaracion
%type <especificador_type> especificador_de_clase_de_almacenamiento
%type <especificador_type> especificador_de_tipo
%type <especificador_type> calificador_de_tipo


/* Tipos de datos */
%token VOID CHAR SHORT INT LONG FLOAT DOUBLE SIGNED UNSIGNED

/* Clases de almacenamiento */
%token TYPEDEF EXTERN STATIC AUTO REGISTER

/* Calificadores de tipo */
%token CONST VOLATILE

/* Estructuras y Enumeraciones */
%token STRUCT UNION ENUM

/* Sentencias */
%token IF ELSE WHILE DO FOR SWITCH CASE DEFAULT BREAK CONTINUE RETURN

	/* Para especificar el no-terminal de inicio de la gramática (el axioma). Si esto se omitiera, se asumiría que es el no-terminal de la primera regla */
%start unidad_de_traduccion

/* Definición de precedencia para resolver el else huérfano */
%nonassoc LOWER_THAN_ELSE
%nonassoc ELSE

/* Fin de la sección de declaraciones de Bison */

/* Inicio de la sección de reglas gramaticales */
%%

unidad_de_traduccion
	: declaracion_externa
	| unidad_de_traduccion declaracion_externa
	;

declaracion_externa
    : especificadores_de_declaracion declarador sentencia_compuesta
      {
          if ($2.es_funcion) {
              agregarFuncion(
                  $2.nombre,
                  $1.tipo,
                  "definicion",
                  $2.linea,
                  $2.parametros
              );
          }
      }
    | especificadores_de_declaracion lista_de_declaradores_init ';'
      {
          NodoDeclarador *aux = (NodoDeclarador *)$2;
          while (aux != NULL) {
              if (!aux->es_funcion) {
                  agregarVariable(aux->nombre, $1.tipo, aux->linea);
              } else {
                  agregarFuncion(aux->nombre, $1.tipo, "declaracion", aux->linea, aux->parametros);
              }
              NodoDeclarador *temp = aux;
              aux = aux->siguiente;
              free(temp);
          }
      }
    | especificadores_de_declaracion ';'
    | error ';'       { registrarEstructuraInvalida(); yyerrok; }
    | error '}'       { registrarEstructuraInvalida(); yyerrok; }
    | error '\n'      { registrarEstructuraInvalida(); yyerrok; }
    ;

sentencia_compuesta
	: '{' '}'
	| '{' lista_de_sentencias '}'
	| '{' lista_de_declaraciones '}'
	| '{' lista_de_declaraciones lista_de_sentencias '}'
	| '{' error '}'		{ registrarEstructuraInvalida(); yyerrok; }
  ;

lista_de_declaraciones
	: declaracion
	| lista_de_declaraciones declaracion
	;

lista_de_sentencias
	: sentencia
	| lista_de_sentencias sentencia
	;

sentencia
	: expresion ';'
  | sentencia_compuesta
/* Selección */
  | IF '(' expresion ')' sentencia %prec LOWER_THAN_ELSE /* utilizamos esta forma para que tenga menor prioridad que else */
    {
        agregarSentencia("if", @1.first_line, @1.first_column);
    }
  | IF '(' expresion ')' sentencia ELSE sentencia
    {
        agregarSentencia("if/else", @1.first_line, @1.first_column);
    }
  | SWITCH '(' expresion ')' sentencia
    {
        agregarSentencia("switch", @1.first_line, @1.first_column);
    }
  /* Iteración */
  | WHILE '(' expresion ')' sentencia
    {
        agregarSentencia("while", @1.first_line, @1.first_column);
    }
  | DO sentencia WHILE '(' expresion ')' ';'
    {
        agregarSentencia("do/while", @1.first_line, @1.first_column);
    }
  | FOR '(' expresion_opt ';' expresion_opt ';' expresion_opt ')' sentencia
    {
        agregarSentencia("for", @1.first_line, @1.first_column);
    }
  /* Etiquetadas */
  | CASE expresion ':' sentencia
    {
        agregarSentencia("case", @1.first_line, @1.first_column);
    }
  | DEFAULT ':' sentencia
    {
        agregarSentencia("default", @1.first_line, @1.first_column);
    }
  /* Salto */
  | CONTINUE ';'
    {
        agregarSentencia("continue", @1.first_line, @1.first_column);
    }
  | BREAK ';'
    {
        agregarSentencia("break", @1.first_line, @1.first_column);
    }
  | RETURN expresion_opt ';'
    {
        agregarSentencia("return", @1.first_line, @1.first_column);
    }
  | error ';'		{ registrarEstructuraInvalida(); yyerrok; }
  | error '\n'	{ registrarEstructuraInvalida(); yyerrok; }
	;
  /* Regla auxiliar para los componentes opcionales del ciclo for o del return */
expresion_opt
  : /* vacio */
  | expresion
  ;

/* ---------------------------------------------------------------------------------------- */
/* Expresiones                                                                                */
/* ---------------------------------------------------------------------------------------- */

expresion_primaria
	: IDENTIFICADOR			
	| CONSTANTE
	| LITERAL_CADENA
	| '(' expresion ')'
	;

expresion_postfija
	: expresion_primaria
	| expresion_postfija '(' ')'
	| expresion_postfija '(' lista_de_argumentos ')'			
	| expresion_postfija INCREMENTO
	| expresion_postfija DECREMENTO
	;

lista_de_argumentos
	: expresion_de_asignacion
	| lista_de_argumentos ',' expresion_de_asignacion
	;

expresion_unaria
	: expresion_postfija
	| INCREMENTO expresion_unaria
	| DECREMENTO expresion_unaria
	;

expresion_multiplicativa
	: expresion_unaria
	| expresion_multiplicativa '*' expresion_unaria
	| expresion_multiplicativa '/' expresion_unaria
	;

expresion_aditiva
	: expresion_multiplicativa
	| expresion_aditiva '+' expresion_multiplicativa
	| expresion_aditiva '-' expresion_multiplicativa
	;

expresion_relacional
	: expresion_aditiva
	| expresion_relacional '<' expresion_aditiva
	| expresion_relacional '>' expresion_aditiva
	| expresion_relacional MENOR_O_IGUAL expresion_aditiva
	| expresion_relacional MAYOR_O_IGUAL expresion_aditiva
	;

expresion_de_igualdad
	: expresion_relacional
	| expresion_de_igualdad IGUALDAD expresion_relacional
	| expresion_de_igualdad DESIGUALDAD expresion_relacional
	;

expresion_and_logica
	: expresion_de_igualdad
	| expresion_and_logica AND_LOGICO expresion_de_igualdad
	;

expresion_or_logica
	: expresion_and_logica
	| expresion_or_logica OR_LOGICO expresion_and_logica
	;

expresion_de_asignacion
	: expresion_or_logica
	| expresion_unaria operador_de_asignacion expresion_de_asignacion
	;

operador_de_asignacion
	: '='
	| ASIGNACION_SUMA
	| ASIGNACION_RESTA
	| ASIGNACION_PRODUCTO
	| ASIGNACION_COCIENTE
        ;

expresion
	: expresion_de_asignacion
	| expresion ',' expresion_de_asignacion
	;

/* ---------------------------------------------------------------------------------------- */
/* Declaraciones (C89/C90)                                                                  */
/* ---------------------------------------------------------------------------------------- */

declaracion
    : especificadores_de_declaracion ';'
    | especificadores_de_declaracion lista_de_declaradores_init ';'
      {
          NodoDeclarador *aux = (NodoDeclarador *)$2;
          while (aux != NULL) {
              if (!aux->es_funcion) {
                  agregarVariable(aux->nombre, $1.tipo, aux->linea);
              } else {
                  agregarFuncion(aux->nombre, $1.tipo, "declaracion", aux->linea, aux->parametros);
              }
              NodoDeclarador *temp = aux;
              aux = aux->siguiente;
              free(temp);
          }
      }
    ;

especificadores_de_declaracion
    : especificador_de_clase_de_almacenamiento
      {
          $$ = $1;
      }
    | especificador_de_clase_de_almacenamiento especificadores_de_declaracion
      {
          $$ = $2;

          if ($1.es_externo)
              $$.es_externo = 1;

          if ($1.es_estatico)
              $$.es_estatico = 1;
      }
    | especificador_de_tipo
      {
          $$ = $1;
      }
    | especificador_de_tipo especificadores_de_declaracion
      {
          $$ = $2;

          if ($1.tipo != NULL) {
              if ($$.tipo != NULL) {
                  char *tipo_completo = malloc(
                      strlen($1.tipo) + strlen($$.tipo) + 2
                  );

                  sprintf(tipo_completo, "%s %s", $1.tipo, $$.tipo);

                  $$.tipo = tipo_completo;
              } else {
                  $$.tipo = $1.tipo;
              }
          }
      }
    | calificador_de_tipo
      {
          $$ = $1;
      }
    | calificador_de_tipo especificadores_de_declaracion
      {
          $$ = $2;
      }
    ;

especificador_de_clase_de_almacenamiento
    : TYPEDEF
      {
          $$.tipo = NULL;
          $$.es_externo = 0;
          $$.es_estatico = 0;
      }
    | EXTERN
      {
          $$.tipo = NULL;
          $$.es_externo = 1;
          $$.es_estatico = 0;
      }
    | STATIC
      {
          $$.tipo = NULL;
          $$.es_externo = 0;
          $$.es_estatico = 1;
      }
    | AUTO
      {
          $$.tipo = NULL;
          $$.es_externo = 0;
          $$.es_estatico = 0;
      }
    | REGISTER
      {
          $$.tipo = NULL;
          $$.es_externo = 0;
          $$.es_estatico = 0;
      }
    ;

especificador_de_tipo
    : VOID
      {
          $$.tipo = "void";
          $$.es_externo = 0;
          $$.es_estatico = 0;
      }
    | CHAR
      {
          $$.tipo = "char";
          $$.es_externo = 0;
          $$.es_estatico = 0;
      }
    | SHORT
      {
          $$.tipo = "short";
          $$.es_externo = 0;
          $$.es_estatico = 0;
      }
    | INT
      {
          $$.tipo = "int";
          $$.es_externo = 0;
          $$.es_estatico = 0;
      }
    | LONG
      {
          $$.tipo = "long";
          $$.es_externo = 0;
          $$.es_estatico = 0;
      }
    | FLOAT
      {
          $$.tipo = "float";
          $$.es_externo = 0;
          $$.es_estatico = 0;
      }
    | DOUBLE
      {
          $$.tipo = "double";
          $$.es_externo = 0;
          $$.es_estatico = 0;
      }
    | SIGNED
      {
          $$.tipo = "signed";
          $$.es_externo = 0;
          $$.es_estatico = 0;
      }
    | UNSIGNED
      {
          $$.tipo = "unsigned";
          $$.es_externo = 0;
          $$.es_estatico = 0;
      }
    ;
calificador_de_tipo
    : CONST
      {
          $$.tipo = NULL;
          $$.es_externo = 0;
          $$.es_estatico = 0;
      }
    | VOLATILE
      {
          $$.tipo = NULL;
          $$.es_externo = 0;
          $$.es_estatico = 0;
      }
    ;

lista_de_declaradores_init
    : declarador_init
      {
          NodoDeclarador *nodo = (NodoDeclarador *)malloc(sizeof(NodoDeclarador));
          nodo->nombre = $1.nombre;
          nodo->es_funcion = $1.es_funcion;
          nodo->linea = $1.linea;
          nodo->parametros = $1.parametros;
          nodo->siguiente = NULL;
          $$ = (void *)nodo;
      }
	| lista_de_declaradores_init ',' declarador_init
      {
          NodoDeclarador *nodo = (NodoDeclarador *)malloc(sizeof(NodoDeclarador));
          nodo->nombre = $3.nombre;
          nodo->es_funcion = $3.es_funcion;
          nodo->linea = $3.linea;
          nodo->parametros = $3.parametros;
          nodo->siguiente = NULL;

          NodoDeclarador *aux = (NodoDeclarador *)$1;
          if (aux == NULL) {
              $$ = (void *)nodo;
          } else {
              NodoDeclarador *curr = aux;
              while (curr->siguiente != NULL)
                  curr = curr->siguiente;
              curr->siguiente = nodo;
              $$ = (void *)aux;
          }
      }
;

declarador_init
	: declarador
	| declarador '=' inicializador
	;

/* ---------------------------------------------------------------------------------------- */
/* Declaradores (El identificador y sus modificadores como punteros o arreglos)           */
/* ---------------------------------------------------------------------------------------- */

declarador
    : puntero declarador_directo
      {
          $$ = $2;
      }
    | declarador_directo
      {
          $$ = $1;
      }
    ;

declarador_directo
    : IDENTIFICADOR
		{
			$$.nombre = $1;
			$$.es_funcion = 0;
			$$.linea = yylloc.first_line;
      $$.parametros = NULL;
      }
    | '(' declarador ')'
      {
          $$ = $2;
		  $$.linea = $2.linea;
      }
    | declarador_directo '[' expresion_constante ']'
      {
          $$ = $1;
          $$.linea = $1.linea;
      }
    | declarador_directo '[' ']'
      {
          $$ = $1;
		  $$.linea = $1.linea;
      }
    | declarador_directo '(' lista_de_tipos_de_parametros ')'
      {
          $$.nombre = $1.nombre;
          $$.es_funcion = 1;
          $$.linea = $1.linea;
          $$.parametros = $3;
      }
    | declarador_directo '(' lista_de_identificadores ')'
      {
          $$.nombre = $1.nombre;
          $$.es_funcion = 1;
          $$.linea = $1.linea;
          $$.parametros = NULL;
      }
    | declarador_directo '(' ')'
      {
          $$.nombre = $1.nombre;
          $$.es_funcion = 1;
          $$.linea = $1.linea;
          $$.parametros = NULL;
      }
    ;

puntero
	: '*'
	| '*' lista_de_calificadores_de_tipo
	| '*' puntero
	| '*' lista_de_calificadores_de_tipo puntero
	;

lista_de_calificadores_de_tipo
	: calificador_de_tipo
	| lista_de_calificadores_de_tipo calificador_de_tipo
	;

lista_de_tipos_de_parametros
    : lista_de_declaraciones_de_parametros
      {
          $$ = $1;
      }
    | lista_de_declaraciones_de_parametros ',' '.' '.' '.'
      {
          $$ = $1;
      }
    ;

lista_de_declaraciones_de_parametros
    : declaracion_de_parametro
      {
          $$ = $1;
      }
    | lista_de_declaraciones_de_parametros ',' declaracion_de_parametro
      {
          Parametro *aux = $1;

          if (aux == NULL) {
              $$ = $3;
          } else {
              while (aux->siguiente != NULL)
                  aux = aux->siguiente;

              aux->siguiente = $3;
              $$ = $1;
          }
      }
    ;

declaracion_de_parametro
	: especificadores_de_declaracion declarador
  {
      $$ = crearParametro($2.nombre, $1.tipo);
  }
	| especificadores_de_declaracion
  {
      $$ = NULL;
  }
	;

lista_de_identificadores
	: IDENTIFICADOR
	| lista_de_identificadores ',' IDENTIFICADOR
	;

/* ---------------------------------------------------------------------------------------- */
/* Inicialización                                                                           */
/* ---------------------------------------------------------------------------------------- */

inicializador
	: expresion_de_asignacion
	| '{' lista_de_inicializadores '}'
	| '{' lista_de_inicializadores ',' '}'
	;

lista_de_inicializadores
	: inicializador
	| lista_de_inicializadores ',' inicializador
	;

expresion_constante
	: expresion
	;

%%
/* Fin de la sección de reglas gramaticales */

/* Inicio de la sección de epílogo (código de usuario) */

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Uso: %s <ruta_archivo>\n", argv[0]);
        return 1;
    }

    yyin = fopen(argv[1], "r");
    if (yyin == NULL) {
        fprintf(stderr, "Error al abrir el archivo '%s'\n", argv[1]);
        return 1;
    }

    inicializarUbicacion();

    #if YYDEBUG
        yydebug = 1;
    #endif

    yyparse();

    printf("* Listado de variables declaradas (tipo de dato y numero de linea):\n");
    imprimirVariables();

    printf("\n* Listado de funciones declaradas o definidas:\n");
    imprimirFunciones();
    
    printf("\n* Listado de sentencias indicando tipo, numero de linea y de columna:\n");
    imprimirSentencias(); 

    printf("\n* Listado de estructuras sintacticas no reconocidas:\n");
    imprimirEstructurasInvalidas();

    printf("\n* Listado de cadenas no reconocidas:\n"); 
    imprimirCadenasNoReconocidas();

    liberarFunciones();
    liberarSentencias();
    liberarEstructurasInvalidas();
    liberarCadenasNoReconocidas(); 
    fclose(yyin);

    return 0;
}

	/* Definición de la funcion yyerror para reportar errores, necesaria para que la funcion yyparse del analizador sintáctico pueda invocarla para reportar un error */
void yyerror(const char* literalCadena) {
    fprintf(stderr, "Bison: %d:%d: %s\n", yylloc.first_line, yylloc.first_column, literalCadena);

    marcarErrorSintactico(yylloc.first_line);
}

/* Fin de la sección de epílogo (código de usuario) */