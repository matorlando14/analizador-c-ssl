
/* Inicio de la sección de definiciones. Aquí: */
    /* 1. Cualquier texto sangrado o encerrado entre '%{' y '%}' (estos últimos dos sin sangrar en líneas ocupadas únicamente por ellos) se copia íntegramente al archivo de salida del analizador léxico (scanner) generado (*.lex.yy.c) */
        /* De esas formas podemos poner declaraciones y definiciones de C y directivas del preprocesador */
    /* 2. Los comentarios (sólo hay de múltiples líneas) sin sangría también se copian tal cual al archivo de salida del analizador léxico (scanner) generado (*.lex.yy.c) */

%{

#include "general.h"

/* Es indispensable que incluyamos el archivo de cabecera con las definiciones de YACC (*.tab.h) que se genera a partir del archivo fuente de YACC (*.y) */
#include "parser.tab.h"

#include <stdlib.h>
#include <string.h>

/* Cada lexema leido se acumula para poder reconstruir el texto de una estructura sintactica no reconocida */
#define YY_USER_ACTION acumularTextoEstructura(yytext);

%}

    /* La siguiente línea define explícitamente a yytext como un puntero a un caracter ( char* yytext; ). Ésta es la opción por defecto si no se pone nada. */
%pointer
    /* Con la siguiente opción la función de análisis int yylex(void); se comporta como si en la sección de usuario existiera la función int yywrap(void) return 1; la cual devuelve verdadero (no-cero), haciendo que una vez que la función de análisis int yylex(void) reciba una indicación de EOF desde YY_INPUT, asuma que no hay nada más para analizar de yyin y finalice (haciendo un return 0;) */
%option noyywrap

    /* Condiciones de arranque inclusivas */
/* %s */
    /* Condiciones de arranque exclusivas */
%x tokenNoReconocido

    /* Declaraciones con cada nombre y su definición; se utilizan para simplificar las reglas */
letra [a-zA-Z_]
digito [0-9]
identificador {letra}({letra}|{digito})*

/* Fin de la sección de definiciones */

/* Inicio de la sección de reglas. Aquí: */
    /* 1. Cualquier texto sangrado o encerrado entre '%{' y '%}' (estos últimos dos sin sangrar en líneas ocupadas únicamente por ellos) se copia íntegramente al archivo de salida del analizador léxico (scanner) generado (*.lex.yy.c) */
        /* Esto podría utilizarse para declarar variables que son locales a la rutina de análisis léxico y (después de las declaraciones) al código que debe ejecutarse siempre que se entra a la rutina de análisis léxico */
    /* 2. NO pueden hacerse comentarios sin sangría, ya que estos no se copian literalmente al archivo de salida del analizador léxico (scanner) generado (*.lex.yy.c) */
%%

    reinicializarUbicacion();

"void"      { yylloc.last_column += yyleng; return VOID; }
"char"      { yylloc.last_column += yyleng; return CHAR; }
"short"     { yylloc.last_column += yyleng; return SHORT; }
"int"       { yylloc.last_column += yyleng; return INT; }
"long"      { yylloc.last_column += yyleng; return LONG; }
"float"     { yylloc.last_column += yyleng; return FLOAT; }
"double"    { yylloc.last_column += yyleng; return DOUBLE; }
"signed"    { yylloc.last_column += yyleng; return SIGNED; }
"unsigned"  { yylloc.last_column += yyleng; return UNSIGNED; }

"if"   { yylloc.last_column += yyleng; return IF; }
"else" { yylloc.last_column += yyleng; return ELSE; }
"while"    { yylloc.last_column += yyleng; return WHILE; }
"do"       { yylloc.last_column += yyleng; return DO; }
"for"      { yylloc.last_column += yyleng; return FOR; }
"switch"   { yylloc.last_column += yyleng; return SWITCH; }
"case"     { yylloc.last_column += yyleng; return CASE; }
"default"  { yylloc.last_column += yyleng; return DEFAULT; }
"break"    { yylloc.last_column += yyleng; return BREAK; }
"continue" { yylloc.last_column += yyleng; return CONTINUE; }
"return"   { yylloc.last_column += yyleng; return RETURN; }

"typedef"   { yylloc.last_column += yyleng; return TYPEDEF; }
"extern"    { yylloc.last_column += yyleng; return EXTERN; }
"static"    { yylloc.last_column += yyleng; return STATIC; }
"auto"      { yylloc.last_column += yyleng; return AUTO; }
"register"  { yylloc.last_column += yyleng; return REGISTER; }

"const"     { yylloc.last_column += yyleng; return CONST; }
"volatile"  { yylloc.last_column += yyleng; return VOLATILE; }

"struct"    { yylloc.last_column += yyleng; return STRUCT; }
"union"     { yylloc.last_column += yyleng; return UNION; }
"enum"      { yylloc.last_column += yyleng; return ENUM; }

"++"        { yylloc.last_column += yyleng; return INCREMENTO; }
"--"        { yylloc.last_column += yyleng; return DECREMENTO; }
"<="        { yylloc.last_column += yyleng; return MENOR_O_IGUAL; }
">="        { yylloc.last_column += yyleng; return MAYOR_O_IGUAL; }
"=="        { yylloc.last_column += yyleng; return IGUALDAD; }
"!="        { yylloc.last_column += yyleng; return DESIGUALDAD; }
"&&"        { yylloc.last_column += yyleng; return AND_LOGICO; }
"||"        { yylloc.last_column += yyleng; return OR_LOGICO; }
"+="        { yylloc.last_column += yyleng; return ASIGNACION_SUMA; }
"-="        { yylloc.last_column += yyleng; return ASIGNACION_RESTA; }
"*="        { yylloc.last_column += yyleng; return ASIGNACION_PRODUCTO; }
"/="        { yylloc.last_column += yyleng; return ASIGNACION_COCIENTE; }

{identificador} {
        yylloc.last_column += yyleng;
        yylval.string_type = strdup(yytext);
        return IDENTIFICADOR;
}

0[xX][0-9a-fA-F]+ {
        yylloc.last_column += yyleng;
        yylval.unsigned_long_type = strtoul(yytext, NULL, 16);
        return CONSTANTE;
}
0[0-7]+ {
        yylloc.last_column += yyleng;
        yylval.unsigned_long_type = strtoul(yytext, NULL, 8);
        return CONSTANTE;
}
{digito}+ {
        yylloc.last_column += yyleng;
        yylval.unsigned_long_type = strtoul(yytext, NULL, 10);
        return CONSTANTE;
}
{digito}*"."{digito}+([eE][+-]?{digito}+)? |
{digito}+"."{digito}*([eE][+-]?{digito}+)? {
        yylloc.last_column += yyleng;
        return CONSTANTE;
}

\"([^\"\\]|\\.)*\"  { yylloc.last_column += yyleng; return LITERAL_CADENA; }

"(" { yylloc.last_column += yyleng; return '('; }
")" { yylloc.last_column += yyleng; return ')'; }
"{" { yylloc.last_column += yyleng; return '{'; }
"}" { yylloc.last_column += yyleng; return '}'; }
"[" { yylloc.last_column += yyleng; return '['; }
"]" { yylloc.last_column += yyleng; return ']'; }
";" { yylloc.last_column += yyleng; return ';'; }
":" { yylloc.last_column += yyleng; return ':'; }
"," { yylloc.last_column += yyleng; return ','; }
"." { yylloc.last_column += yyleng; return '.'; }
"=" { yylloc.last_column += yyleng; return '='; }
"<" { yylloc.last_column += yyleng; return '<'; }
">" { yylloc.last_column += yyleng; return '>'; }
"+" { yylloc.last_column += yyleng; return '+'; }
"-" { yylloc.last_column += yyleng; return '-'; }
"*" { yylloc.last_column += yyleng; return '*'; }
"/" { yylloc.last_column += yyleng; return '/'; }

[ \t]+ { yylloc.first_column = yylloc.last_column += yyleng; }


\r?\n {
    int cierraEstructuraInvalida = hayErrorSintacticoPendiente();

    finalizarCadenaNoReconocida();

    yylloc.first_line = yylloc.last_line += 1;
    yylloc.first_column = yylloc.last_column = INICIO_CONTEO_COLUMNA;

    /* Fuera de un error el parser nunca ve este token, asi que la gramatica no se altera */
    if (cierraEstructuraInvalida) {
        return '\n';
    }
}



[^ \t\n] {
    iniciarCadenaNoReconocida(yytext, yylloc.first_line, yylloc.first_column);
    yylloc.last_column += yyleng;
    fprintf(stderr, "Flex: %d:%d: Error lexico: token no reconocido: %s",
            yylloc.first_line, yylloc.first_column, yytext);
    BEGIN(tokenNoReconocido);
}
    /* Recuperacion lexica: se descarta todo hasta el proximo espacio, tabulador o fin de linea */
<tokenNoReconocido>{
    " "|\t|\n {
        yyless(0);
        finalizarCadenaNoReconocida();
        fprintf(stderr, "\n");
        BEGIN(INITIAL);
    }
    [^ \t\n]+ {
        continuarCadenaNoReconocida(yytext);
        yylloc.last_column += yyleng;
        finalizarCadenaNoReconocida();
        fprintf(stderr, "%s\n", yytext);
        BEGIN(INITIAL);
    }
    <<EOF>> {
        finalizarCadenaNoReconocida();
        fprintf(stderr, "\n");
        BEGIN(INITIAL);
        yyterminate();
    }
}

    /* Reglas por defecto de Flex: */
        /* <*>.|\n { ECHO; } */
            /* (ECHO; escribe yytext en la salida del escáner: FILE* yyout (variable global a la cual por defecto se le asigna stdout)) */
        /* <<EOF>> { yyterminate(); } */
            /* (yyterminate(); hace que la función yylex finalice retornando un 0, indicando un fin-de-entrada (EOF)) */

%%
/* Fin de la sección de reglas */ 

/* Inicio de la sección de código de usuario, la cual: */
	/* 1. Se utiliza para rutinas de complemento que llaman al analizador léxico o son llamadas por este; la presencia de esta sección es opcional */
    /* 2. Toda esta sección simplemente se copia íntegramente al archivo de salida del analizador léxico (scanner) generado (*.lex.yy.c) */

/* Fin de la sección de código de usuario */