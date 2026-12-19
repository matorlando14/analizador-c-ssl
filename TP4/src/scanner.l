
/* Inicio de la sección de definiciones. Aquí: */
    /* 1. Cualquier texto sangrado o encerrado entre '%{' y '%}' (estos últimos dos sin sangrar en líneas ocupadas únicamente por ellos) se copia íntegramente al archivo de salida del analizador léxico (scanner) generado (*.lex.yy.c) */
        /* De esas formas podemos poner declaraciones y definiciones de C y directivas del preprocesador */
    /* 2. Los comentarios (sólo hay de múltiples líneas) sin sangría también se copian tal cual al archivo de salida del analizador léxico (scanner) generado (*.lex.yy.c) */

%{

#include <string.h>
#include <stdlib.h>

#include "general.h"
#include "symtab.h"

/* Es indispensable que incluyamos el archivo de cabecera con las definiciones de YACC (*.tab.h) que se genera a partir del archivo fuente de YACC (*.y) */
#include "parser.tab.h"


#define YY_USER_ACTION if (YY_START != tokenNoReconocido) acumularTextoEstructuraConUbicacion(yytext, yylloc.first_line);

%}

    /* La siguiente línea define explícitamente a yytext como un puntero a un caracter ( char* yytext; ). Ésta es la opción por defecto si no se pone nada. */
%pointer
    /* Con la siguiente opción la función de análisis int yylex(void); se comporta como si en la sección de usuario existiera la función int yywrap(void) return 1; la cual devuelve verdadero (no-cero), haciendo que una vez que la función de análisis int yylex(void) reciba una indicación de EOF desde YY_INPUT, asuma que no hay nada más para analizar de yyin y finalice (haciendo un return 0;) */
%option noyywrap

    /* Condiciones de arranque exclusivas */
%x tokenNoReconocido

    /* Declaraciones con cada nombre y su definición; se utilizan para simplificar las reglas */
digito          [0-9]
letra           [a-zA-Z_]
alfanum         [a-zA-Z_0-9]
espacio         [ \t]

/* Constantes numéricas */
entero_dec      [1-9]{digito}*|0
entero_oct      0[0-7]+
entero_hex      0[xX][0-9a-fA-F]+
entero          {entero_dec}|{entero_oct}|{entero_hex}
flotante        {digito}+"."{digito}*([eE][+-]?{digito}+)?|{digito}*"."{digito}+([eE][+-]?{digito}+)?

/* Fin de la sección de definiciones */

/* Inicio de la sección de reglas. Aquí: */
    /* 1. Cualquier texto sangrado o encerrado entre '%{' y '%}' (estos últimos dos sin sangrar en líneas ocupadas únicamente por ellos) se copia íntegramente al archivo de salida del analizador léxico (scanner) generado (*.lex.yy.c) */
        /* Esto podría utilizarse para declarar variables que son locales a la rutina de análisis léxico y (después de las declaraciones) al código que debe ejecutarse siempre que se entra a la rutina de análisis léxico */
    /* 2. NO pueden hacerse comentarios sin sangría, ya que estos no se copian literalmente al archivo de salida del analizador léxico (scanner) generado (*.lex.yy.c) */
%%

    reinicializarUbicacion();

    /* ── Palabras clave de C ── */
"int"           { yylloc.last_column += yyleng; return KW_INT; }
"unsigned"      { yylloc.last_column += yyleng; return KW_UNSIGNED; }
"long"          { yylloc.last_column += yyleng; return KW_LONG; }
"float"         { yylloc.last_column += yyleng; return KW_FLOAT; }
"double"        { yylloc.last_column += yyleng; return KW_DOUBLE; }
"char"          { yylloc.last_column += yyleng; return KW_CHAR; }
"void"          { yylloc.last_column += yyleng; return KW_VOID; }
"const"         { yylloc.last_column += yyleng; return KW_CONST; }

"if"            { yylloc.last_column += yyleng; return KW_IF; }
"else"          { yylloc.last_column += yyleng; return KW_ELSE; }
"while"         { yylloc.last_column += yyleng; return KW_WHILE; }
"do"            { yylloc.last_column += yyleng; return KW_DO; }
"for"           { yylloc.last_column += yyleng; return KW_FOR; }
"switch"        { yylloc.last_column += yyleng; return KW_SWITCH; }
"case"          { yylloc.last_column += yyleng; return KW_CASE; }
"default"       { yylloc.last_column += yyleng; return KW_DEFAULT; }
"break"         { yylloc.last_column += yyleng; return KW_BREAK; }
"continue"      { yylloc.last_column += yyleng; return KW_CONTINUE; }
"return"        { yylloc.last_column += yyleng; return KW_RETURN; }

    /* ── Identificadores ── */
{letra}{alfanum}* {
        yylloc.last_column += yyleng;
        yylval.str_val = strdup(yytext);
        return IDENTIFICADOR;
    }

    /* ── Constantes flotantes (antes que enteros para no confundir el punto) ── */
{flotante} {
        yylloc.last_column += yyleng;
        yylval.tipo_base = TIPO_FLOAT;
        return CONSTANTE_FLOTANTE;
    }

    /* ── Constantes enteras ── */
{entero} {
        yylloc.last_column += yyleng;
        yylval.tipo_base = TIPO_INT;
        return CONSTANTE_ENTERA;
    }

    /* ── Constante de carácter: 'x' ── */
\'([^'\\]|\\.)?\' {
        yylloc.last_column += yyleng;
        yylval.tipo_base = TIPO_CHAR;
        return CONSTANTE_CARACTER;
    }

    /* ── Literal de cadena: "..." ── */
\"([^"\\]|\\.)*\" {
        yylloc.last_column += yyleng;
        yylval.str_val = strdup(yytext);
        return LITERAL_CADENA;
    }

    /* ── Operadores compuestos (primero, antes de los simples) ── */
"++"            { yylloc.last_column += yyleng; return OP_INC; }
"--"            { yylloc.last_column += yyleng; return OP_DEC; }
"&&"            { yylloc.last_column += yyleng; return OP_AND; }
"||"            { yylloc.last_column += yyleng; return OP_OR; }
"<="            { yylloc.last_column += yyleng; return OP_LEQ; }
">="            { yylloc.last_column += yyleng; return OP_GEQ; }
"=="            { yylloc.last_column += yyleng; return OP_EQ; }
"!="            { yylloc.last_column += yyleng; return OP_NEQ; }
"+="            { yylloc.last_column += yyleng; return OP_ASIG_ADD; }
"-="            { yylloc.last_column += yyleng; return OP_ASIG_SUB; }
"*="            { yylloc.last_column += yyleng; return OP_ASIG_MUL; }
"/="            { yylloc.last_column += yyleng; return OP_ASIG_DIV; }

    /* ── Operadores y puntuación simples ── */
"+"             { yylloc.last_column += yyleng; return '+'; }
"-"             { yylloc.last_column += yyleng; return '-'; }
"*"             { yylloc.last_column += yyleng; return '*'; }
"/"             { yylloc.last_column += yyleng; return '/'; }
"<"             { yylloc.last_column += yyleng; return '<'; }
">"             { yylloc.last_column += yyleng; return '>'; }
"!"             { yylloc.last_column += yyleng; return '!'; }
"="             { yylloc.last_column += yyleng; return '='; }
"("             { yylloc.last_column += yyleng; return '('; }
")"             { yylloc.last_column += yyleng; return ')'; }
"{"             { yylloc.last_column += yyleng; return '{'; }
"}"             { yylloc.last_column += yyleng; return '}'; }
";"             { yylloc.last_column += yyleng; return ';'; }
","             { yylloc.last_column += yyleng; return ','; }
":"             { yylloc.last_column += yyleng; return ':'; }

    /* ── Espacios y tabulaciones (ignorar, solo avanzar columna) ── */
{espacio}+      { yylloc.first_column = yylloc.last_column += yyleng; }

    /* ── Salto de linea ── */
\r?\n {
        int cierraEstructuraInvalida = hayErrorSintacticoPendiente();
        finalizarCadenaNoReconocida();
        yylloc.first_line = yylloc.last_line += 1;
        yylloc.first_column = yylloc.last_column = INICIO_CONTEO_COLUMNA;
        /* Fuera de un error el parser nunca ve este token */
        if (cierraEstructuraInvalida) {
            return '\n';
        }
    }

    /* ── Tokens no reconocidos: acumular hasta espacio/tab/newline (igual que TP3) ── */
[^ \t\n] {
        descartarUltimoTokenEstructura();
        iniciarCadenaNoReconocida(yytext, yylloc.first_line, yylloc.first_column);
        yylloc.last_column += yyleng;
        BEGIN(tokenNoReconocido);
    }

<tokenNoReconocido>{
    " "|\t|\n {
            yyless(0);
            finalizarCadenaNoReconocida();
            BEGIN(INITIAL);
        }
    [^ \t\n]+ {
            continuarCadenaNoReconocida(yytext);
            yylloc.last_column += yyleng;
            finalizarCadenaNoReconocida();
            BEGIN(INITIAL);
        }
    <<EOF>> {
            finalizarCadenaNoReconocida();
            BEGIN(INITIAL);
            yyterminate();
        }
}

%%
/* Fin de la sección de reglas */

/* Inicio de la sección de código de usuario, la cual: */
	/* 1. Se utiliza para rutinas de complemento que llaman al analizador léxico o son llamadas por este; la presencia de esta sección es opcional */
    /* 2. Toda esta sección simplemente se copia íntegramente al archivo de salida del analizador léxico (scanner) generado (*.lex.yy.c) */

/* Fin de la sección de código de usuario */