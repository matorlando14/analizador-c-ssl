%{
#include "scanner.h"
#include <stdlib.h>
#include <math.h>

/* Seguimiento de posición */
int yylinea = 1;
int yycolumna = 1;

#define ACTUALIZAR_COL() (yycolumna += yyleng)

%}

%option noyywrap

/* Definiciones */
SUFIJO_ENT  ([uU]|[lL]|[uU][lL]|[lL][uU]|[uU][lL][lL]|[lL][lL][uU]|[lL][lL]|[uU][lL][lL])
SUFIJO_REAL ([fFlL])
DIG_DEC     [0-9]
DIG_OCT     [0-7]
DIG_HEX     [0-9a-fA-F]
STRING      \"(\\.|[^\\"\n])*\" 

CONST_DEC   [1-9]{DIG_DEC}*{SUFIJO_ENT}?
CONST_OCT   0{DIG_OCT}*{SUFIJO_ENT}?
CONST_HEX   0[xX]{DIG_HEX}+{SUFIJO_ENT}?

EXP         ([eE][+-]?{DIG_DEC}+)
CONST_REAL  ({DIG_DEC}+"."{DIG_DEC}*{EXP}?{SUFIJO_REAL}?|"."{DIG_DEC}+{EXP}?{SUFIJO_REAL}?|{DIG_DEC}+{EXP}{SUFIJO_REAL}?)

ESC_SIMPLE  (\\[ntrbfva\\\'\"?])
ESC_OCT     (\\{DIG_OCT}{1,3})
ESC_HEX     (\\x{DIG_HEX}+)
ESCAPE      ({ESC_SIMPLE}|{ESC_OCT}|{ESC_HEX})
CHAR_SIMPLE ([^\'\\\n])

CONST_CHAR  \'({CHAR_SIMPLE}|{ESCAPE})\'
IDENTIFICADOR [_a-zA-Z]([_a-zA-Z]|[0-9])*
OPERADOR ("++"|"--"|"=="|"!="|"<="|">="|"&&"|"||"|"<<"|">>"|"+="|"-="|"*="|"/="|"%="|"="|"+"|"-"|"*"|"/"|"%"|"<"|">"|"!"|"&"|"|"|"^"|"~")
PUNTUACION [\[\](){};,:.]
BASURA [^a-zA-Z0-9_ \t\r\n\[\](){};,:.\+\-\*/%<>\!&\|\^~=\"\'\\]
NO_RECONOCIDO ({BASURA}+[a-zA-Z0-9_]*)+|([a-zA-Z0-9_]+{BASURA}+[a-zA-Z0-9_]*)+
%%

"//".* { 
    /* Ignorar comentarios de una linea */ 
    ACTUALIZAR_COL();
}

"/*"([^*]|\*+[^*/])*\*+"/" {
    /* Ignorar comentarios multilinea */
    for(int i = 0; yytext[i] != '\0'; i++) {
        if(yytext[i] == '\n') {
            yylinea++;
            yycolumna = 1;
        } else {
            yycolumna++;
        }
    }
}

{CONST_HEX} {
    add_hexadecimal(yytext);
    ACTUALIZAR_COL();
}

{CONST_OCT} {
    add_octal(yytext);
    ACTUALIZAR_COL();
}

{CONST_DEC} {
    add_decimal(yytext);
    ACTUALIZAR_COL();
}

{CONST_REAL} {
    double parte_entera, mantisa;
    double val = strtod(yytext, NULL);
    mantisa = modf(val, &parte_entera);
    agregar_real(yytext, parte_entera, mantisa);
    ACTUALIZAR_COL();
}

{CONST_CHAR} {
    agregar_char(yytext);
    ACTUALIZAR_COL();
}

auto|register|static|extern|typedef {
    add_reservada(yytext, CLASE_ALMACENAMIENTO, yylinea, yycolumna);
    ACTUALIZAR_COL();
}

void|char|short|int|long|float|double|signed|unsigned {
    add_reservada(yytext, ESPECIFICADOR_TIPO, yylinea, yycolumna);
    ACTUALIZAR_COL();
}

const|volatile {
    add_reservada(yytext, CALIFICADOR_TIPO, yylinea, yycolumna);
    ACTUALIZAR_COL();
}

struct|union {
    add_reservada(yytext, STRUCT_UNION, yylinea, yycolumna);
    ACTUALIZAR_COL();
}

enum {
    add_reservada(yytext, ENUMERACION, yylinea, yycolumna);
    ACTUALIZAR_COL();
}

case|default {
    add_reservada(yytext, ETIQUETA, yylinea, yycolumna);
    ACTUALIZAR_COL();
}

if|else|switch { 
    add_reservada(yytext, SELECCION, yylinea, yycolumna);
    ACTUALIZAR_COL();
}

do|while|for {
    add_reservada(yytext, ITERACION, yylinea, yycolumna);
    ACTUALIZAR_COL();
}

goto|continue|break|return {
    add_reservada(yytext, SALTO, yylinea, yycolumna);
    ACTUALIZAR_COL();
}

sizeof {
    add_reservada(yytext, UNARIO, yylinea, yycolumna);
    ACTUALIZAR_COL();
}

{IDENTIFICADOR} {
    add_identificador(yytext);
    ACTUALIZAR_COL();
}

{OPERADOR} {
    add_operador_o_puntuacion(yytext);
    ACTUALIZAR_COL();
}

{PUNTUACION} {
    add_operador_o_puntuacion(yytext);
    ACTUALIZAR_COL();
}

{STRING} {
    add_string(yytext);
    ACTUALIZAR_COL();
}

\n {
    yylinea++;
    yycolumna = 1;
}

[ \t\r]+ {
    ACTUALIZAR_COL();
}

. {
    add_nonreco(yytext, yylinea, yycolumna);
    ACTUALIZAR_COL();
}

{NO_RECONOCIDO} {
    add_nonreco(yytext, yylinea, yycolumna);
    ACTUALIZAR_COL();
}

%%

int main(int argc, char *argv[]) {
    if (argc > 1) {
        yyin = fopen(argv[1], "r");
        if (yyin == NULL) {
            fprintf(stderr, "Error al abrir '%s'\n", argv[1]);
            return EXIT_FAILURE;
        }
    }

    yylex();

    imprimir_listas();

    if (yyin != NULL) {
        fclose(yyin);
    }

    return EXIT_SUCCESS;
}
