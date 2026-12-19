/* En los archivos (*.c) se pueden poner tanto DECLARACIONES como DEFINICIONES de C, asi como directivas de preprocesador */
/* Recordar solamente indicar archivos *.h en las directivas de preprocesador #include, nunca archivos *.c */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "general.h"

extern YYLTYPE yylloc;

/* Listas globales de errores lexicos y sintacticos */
static ErrorLexico    *errLex_cabeza  = NULL;
static ErrorLexico    *errLex_cola    = NULL;
static ErrorSintactico *errSin_cabeza = NULL;
static ErrorSintactico *errSin_cola   = NULL;

void pausa(void) { printf("Presione ENTER para continuar...\n"); getchar(); }

void inicializarUbicacion(void) {
    yylloc.first_line = yylloc.last_line = INICIO_CONTEO_LINEA;
    yylloc.first_column = yylloc.last_column = INICIO_CONTEO_COLUMNA;
}

void reinicializarUbicacion(void) {
    yylloc.first_line = yylloc.last_line;
    yylloc.first_column = yylloc.last_column;
}

void registrarErrorLexico(int linea, int columna, const char *token) {
    ErrorLexico *e = (ErrorLexico *)malloc(sizeof(ErrorLexico));
    if (!e) { perror("malloc"); exit(1); }
    e->linea = linea; e->columna = columna;
    e->token = token ? strdup(token) : NULL; e->siguiente = NULL;
    if (!errLex_cabeza) { errLex_cabeza = errLex_cola = e; }
    else                { errLex_cola->siguiente = e; errLex_cola = e; }
}

void registrarErrorSintactico(int linea, const char *fragmento) {
    ErrorSintactico *e = (ErrorSintactico *)malloc(sizeof(ErrorSintactico));
    if (!e) { perror("malloc"); exit(1); }
    e->linea = linea;
    e->fragmento = fragmento ? strdup(fragmento) : NULL; e->siguiente = NULL;
    if (!errSin_cabeza) { errSin_cabeza = errSin_cola = e; }
    else                { errSin_cola->siguiente = e; errSin_cola = e; }
}

void imprimirErroresSintacticos(void) {
    printf("\n* Listado de errores sintacticos:\n");
    if (!errSin_cabeza) { printf("-\n"); return; }
    ErrorSintactico *e = errSin_cabeza;
    while (e) { printf("\"%s\": linea %d\n", e->fragmento ? e->fragmento : "", e->linea); e = e->siguiente; }
}

void imprimirErroresLexicos(void) {
    printf("\n* Listado de errores lexicos:\n");
    if (!errLex_cabeza) { printf("-\n"); return; }
    ErrorLexico *e = errLex_cabeza;
    while (e) { printf("%s: linea %d, columna %d\n", e->token ? e->token : "", e->linea, e->columna); e = e->siguiente; }
}

void liberarErrores(void) {
    ErrorLexico *el = errLex_cabeza;
    while (el) { ErrorLexico *sig = el->siguiente; free(el->token); free(el); el = sig; }
    errLex_cabeza = errLex_cola = NULL;
    ErrorSintactico *es = errSin_cabeza;
    while (es) { ErrorSintactico *sig = es->siguiente; free(es->fragmento); free(es); es = sig; }
    errSin_cabeza = errSin_cola = NULL;
    liberarCadenasNoReconocidas();
}


static char  *textoEstructura         = NULL;
static size_t longitudTexto           = 0;
static size_t capacidadTexto          = 0;
static size_t longitudTextoAnterior   = 0;
static int    comienzaEstructuraNueva = 1;
static int    profundidadParentesis   = 0;
static int    hayErrorSintactico      = 0;
static int    lineaDelError           = 0;
static int    lineaInicioEstructura   = 1;

static void vaciarTextoEstructura(void) {
    longitudTexto = 0;
    longitudTextoAnterior = 0;
    if (textoEstructura) textoEstructura[0] = '\0';
}

static void anexarEnBuffer(char **buf, size_t *lon, size_t *cap, const char *texto) {
    size_t lon_nuevo = strlen(texto);
    size_t necesario = *lon + lon_nuevo + 1;
    if (necesario > *cap) {
        char *ampliado = (char *)realloc(*buf, necesario * 2);
        if (!ampliado) return;
        *buf = ampliado; *cap = necesario * 2;
    }
    memcpy(*buf + *lon, texto, lon_nuevo + 1);
    *lon += lon_nuevo;
}

static char *copiarTextoNormalizado(const char *texto) {
    char  *norm = (char *)malloc(strlen(texto) + 1);
    size_t pos = 0; int huboEsp = 0;
    if (!norm) return NULL;
    for (size_t i = 0; texto[i]; i++) {
        if (isspace((unsigned char)texto[i])) { huboEsp = 1; continue; }
        if (huboEsp && pos > 0) { norm[pos++] = ' '; }
        huboEsp = 0; norm[pos++] = texto[i];
    }
    norm[pos] = '\0'; return norm;
}

void acumularTextoEstructuraConUbicacion(const char *lexema, int linea) {
    if (!lexema || lexema[0] == '\0') return;
    if (hayErrorSintactico) return;

    /* Ignorar tokens de espacio/salto de línea para la estructura */
    if (isspace((unsigned char)lexema[0])) return;

    if (comienzaEstructuraNueva) {
        vaciarTextoEstructura();
        lineaInicioEstructura = linea;
    }
    comienzaEstructuraNueva = 0;

    longitudTextoAnterior = longitudTexto;
    if (longitudTexto > 0) {
        anexarEnBuffer(&textoEstructura, &longitudTexto, &capacidadTexto, " ");
    }
    anexarEnBuffer(&textoEstructura, &longitudTexto, &capacidadTexto, lexema);

    if      (strcmp(lexema, "(") == 0) profundidadParentesis++;
    else if (strcmp(lexema, ")") == 0 && profundidadParentesis > 0) profundidadParentesis--;
    if (strcmp(lexema, "{") == 0 || strcmp(lexema, "}") == 0 ||
        strcmp(lexema, ":") == 0 ||
        (strcmp(lexema, ";") == 0 && profundidadParentesis == 0))
        comienzaEstructuraNueva = 1;
}

void acumularTextoEstructura(const char *lexema) {
    acumularTextoEstructuraConUbicacion(lexema, 1);
}

void descartarUltimoTokenEstructura(void) {
    longitudTexto = longitudTextoAnterior;
    if (textoEstructura) textoEstructura[longitudTexto] = '\0';
}

int hayErrorSintacticoPendiente(void) { return hayErrorSintactico; }

void marcarErrorSintactico(int linea) {
    if (hayErrorSintactico) return;
    hayErrorSintactico = 1;
    lineaDelError = (lineaInicioEstructura > 0) ? lineaInicioEstructura : linea;
    /* Revertir el último token que causó el error de sintaxis */
    longitudTexto = longitudTextoAnterior;
    if (textoEstructura) textoEstructura[longitudTexto] = '\0';
}

void registrarEstructuraInvalida(void) {
    char *texto;
    if (!hayErrorSintactico) return;
    texto = copiarTextoNormalizado(textoEstructura ? textoEstructura : "");
    hayErrorSintactico = 0;
    comienzaEstructuraNueva = 1;
    profundidadParentesis = 0;
    vaciarTextoEstructura();
    if (!texto || texto[0] == '\0') { free(texto); return; }
    registrarErrorSintactico(lineaDelError, texto);
    free(texto);
}

/* Cadenas no reconocidas lexicamente  */

static CadenaNoReconocida *listaCadenas = NULL;
static CadenaNoReconocida *ultimaCadena = NULL;
static char  *cadenaEnCurso    = NULL;
static size_t longitudCadena   = 0;
static size_t capacidadCadena  = 0;
static int    hayCadenaEnCurso = 0;
static int    lineaCadena      = 0;
static int    columnaCadena    = 0;

static void vaciarCadenaEnCurso(void) {
    longitudCadena = 0;
    if (cadenaEnCurso) cadenaEnCurso[0] = '\0';
}

static void agregarCadenaNoReconocida(const char *texto, int linea, int columna) {
    CadenaNoReconocida *nueva = (CadenaNoReconocida *)malloc(sizeof(CadenaNoReconocida));
    if (!nueva) return;
    nueva->texto = strdup(texto); nueva->linea = linea;
    nueva->columna = columna; nueva->siguiente = NULL;
    if (!listaCadenas) { listaCadenas = ultimaCadena = nueva; }
    else               { ultimaCadena->siguiente = nueva; ultimaCadena = nueva; }
}

void iniciarCadenaNoReconocida(const char *texto, int linea, int columna) {
    finalizarCadenaNoReconocida();
    hayCadenaEnCurso = 1; lineaCadena = linea; columnaCadena = columna;
    anexarEnBuffer(&cadenaEnCurso, &longitudCadena, &capacidadCadena, texto);
}

void continuarCadenaNoReconocida(const char *texto) {
    if (!hayCadenaEnCurso) return;
    anexarEnBuffer(&cadenaEnCurso, &longitudCadena, &capacidadCadena, texto);
}

void finalizarCadenaNoReconocida(void) {
    if (!hayCadenaEnCurso) return;
    hayCadenaEnCurso = 0;
    if (cadenaEnCurso && cadenaEnCurso[0] != '\0') {
        agregarCadenaNoReconocida(cadenaEnCurso, lineaCadena, columnaCadena);
        registrarErrorLexico(lineaCadena, columnaCadena, cadenaEnCurso);
    }
    vaciarCadenaEnCurso();
}

void imprimirCadenasNoReconocidas(void) {
    CadenaNoReconocida *actual = listaCadenas;
    if (!actual) { printf("-\n"); return; }
    while (actual) {
        printf("%s: linea %d, columna %d\n", actual->texto, actual->linea, actual->columna);
        actual = actual->siguiente;
    }
}

void liberarCadenasNoReconocidas(void) {
    CadenaNoReconocida *actual = listaCadenas;
    while (actual) {
        CadenaNoReconocida *sig = actual->siguiente;
        free(actual->texto); free(actual); actual = sig;
    }
    listaCadenas = ultimaCadena = NULL;
    free(cadenaEnCurso); cadenaEnCurso = NULL;
    longitudCadena = capacidadCadena = 0;
    hayCadenaEnCurso = lineaCadena = columnaCadena = 0;
    free(textoEstructura); textoEstructura = NULL;
    longitudTexto = capacidadTexto = 0;
    comienzaEstructuraNueva = profundidadParentesis = 0;
    hayErrorSintactico = lineaDelError = 0;
}