#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "symtab.h"

/* Estado global del módulo (acceso solo interno)*/

/* Lista enlazada de TODOS los símbolos en orden de inserción. */
static EntradaTS *ts_cabeza     = NULL;
static EntradaTS *ts_cola       = NULL;


static EntradaTS **lista_variables  = NULL;
static int          cant_variables  = 0;
static int          cap_variables   = 0;

static EntradaTS **lista_funciones  = NULL;
static int          cant_funciones  = 0;
static int          cap_funciones   = 0;

/* Lista enlazada de errores semánticos, ordenada por (linea, columna). */
static ErrorSemantico *errores_cabeza = NULL;

/* Helpers internos */

static char *duplicar(const char *s) {
    if (!s) return NULL;
    char *copia = (char *)malloc(strlen(s) + 1);
    if (!copia) { perror("malloc"); exit(1); }
    strcpy(copia, s);
    return copia;
}

static void *xmalloc(size_t n) {
    void *p = malloc(n);
    if (!p) { perror("malloc"); exit(1); }
    return p;
}

/* Agrega una EntradaTS a la lista de variables del reporte */
static void registrarVariable(EntradaTS *e) {
    if (cant_variables >= cap_variables) {
        cap_variables = (cap_variables == 0) ? 8 : cap_variables * 2;
        lista_variables = (EntradaTS **)realloc(lista_variables,
                                                cap_variables * sizeof(EntradaTS *));
        if (!lista_variables) { perror("realloc"); exit(1); }
    }
    lista_variables[cant_variables++] = e;
}

/* Agrega una EntradaTS a la lista de funciones del reporte */
static void registrarFuncionEnLista(EntradaTS *e) {
    if (cant_funciones >= cap_funciones) {
        cap_funciones = (cap_funciones == 0) ? 8 : cap_funciones * 2;
        lista_funciones = (EntradaTS **)realloc(lista_funciones,
                                                cap_funciones * sizeof(EntradaTS *));
        if (!lista_funciones) { perror("realloc"); exit(1); }
    }
    lista_funciones[cant_funciones++] = e;
}

/* Utilidades de tipo (implementación) */

const char *tipoBaseStr(TipoBase t) {
    switch (t) {
        case TIPO_INT:           return "int";
        case TIPO_UNSIGNED_INT:  return "unsigned int";
        case TIPO_LONG:          return "long";
        case TIPO_UNSIGNED_LONG: return "unsigned long";
        case TIPO_FLOAT:         return "float";
        case TIPO_DOUBLE:        return "double";
        case TIPO_CHAR:          return "char";
        case TIPO_VOID:          return "void";
        case TIPO_CHAR_PTR:      return "char *";
        case TIPO_FUN_PTR:       return "void (*)(void)";
        case TIPO_DESCONOCIDO:   return "<desconocido>";
        default:                 return "<desconocido>";
    }
}

static char _buf_tipo[64];

const char *tipoCompletoStr(TipoSimbolo t) {
    if (t.esConst)
        snprintf(_buf_tipo, sizeof(_buf_tipo), "const %s", tipoBaseStr(t.base));
    else
        snprintf(_buf_tipo, sizeof(_buf_tipo), "%s", tipoBaseStr(t.base));
    return _buf_tipo;
}


char *firmaFuncionStr(TipoSimbolo retorno, Parametro *params, int numParams) {
    /* Tamaño máximo estimado: retorno + "()" + params */
    size_t tam = 128 + (size_t)numParams * 48;
    char *buf = (char *)xmalloc(tam);
    size_t pos = 0;

    pos += (size_t)snprintf(buf + pos, tam - pos, "%s(", tipoCompletoStr(retorno));

    if (numParams == 0) {
        pos += (size_t)snprintf(buf + pos, tam - pos, "void");
    } else {
        Parametro *p = params;
        int i = 0;
        while (p) {
            if (i > 0) pos += (size_t)snprintf(buf + pos, tam - pos, ", ");
            pos += (size_t)snprintf(buf + pos, tam - pos, "%s",
                                    tipoCompletoStr(p->tipo));
            p = p->siguiente;
            i++;
        }
    }
    snprintf(buf + pos, tam - pos, ")");
    return buf;
}

int tiposIguales(TipoSimbolo a, TipoSimbolo b) {
    return (a.base == b.base) && (a.esConst == b.esConst);
}

int parametrosIguales(Parametro *a, int na, Parametro *b, int nb) {
    if (na != nb) return 0;
    while (a && b) {
        if (!tiposIguales(a->tipo, b->tipo)) return 0;
        a = a->siguiente;
        b = b->siguiente;
    }
    return 1;
}

Parametro *crearParametro(const char *nombre, TipoSimbolo tipo) {
    Parametro *p = (Parametro *)xmalloc(sizeof(Parametro));
    p->nombre    = duplicar(nombre);
    p->tipo      = tipo;
    p->siguiente = NULL;
    return p;
}

void agregarParametro(Parametro **cabeza, int *count, Parametro *nuevo) {
    if (!*cabeza) {
        *cabeza = nuevo;
    } else {
        Parametro *cur = *cabeza;
        while (cur->siguiente) cur = cur->siguiente;
        cur->siguiente = nuevo;
    }
    if (count) (*count)++;
}

void liberarParametros(Parametro *cabeza) {
    while (cabeza) {
        Parametro *sig = cabeza->siguiente;
        free(cabeza->nombre);
        free(cabeza);
        cabeza = sig;
    }
}

int esNumerico(TipoBase t) {
    return t == TIPO_INT || t == TIPO_UNSIGNED_INT ||
           t == TIPO_LONG || t == TIPO_UNSIGNED_LONG ||
           t == TIPO_FLOAT || t == TIPO_DOUBLE || t == TIPO_CHAR;
}

int esPuntero(TipoBase t) {
    return t == TIPO_CHAR_PTR || t == TIPO_FUN_PTR;
}

/* Tabla de Símbolos: inicialización y destrucción */

void inicializarTS(void) {
    ts_cabeza       = NULL;
    ts_cola         = NULL;
    lista_variables = NULL;
    cant_variables  = 0;
    cap_variables   = 0;
    lista_funciones = NULL;
    cant_funciones  = 0;
    cap_funciones   = 0;
    errores_cabeza  = NULL;
}

void destruirTS(void) {
    /* Liberar entradas de la TS */
    EntradaTS *cur = ts_cabeza;
    while (cur) {
        EntradaTS *sig = cur->siguiente;
        free(cur->nombre);
        liberarParametros(cur->parametros);
        free(cur);
        cur = sig;
    }
    ts_cabeza = ts_cola = NULL;

    /* Liberar listas de reporte */
    free(lista_variables);
    lista_variables = NULL; cant_variables = 0; cap_variables = 0;
    free(lista_funciones);
    lista_funciones = NULL; cant_funciones = 0; cap_funciones = 0;

    /* Liberar errores semánticos */
    ErrorSemantico *e = errores_cabeza;
    while (e) {
        ErrorSemantico *sig = e->siguiente;
        free(e->mensaje);
        free(e->nota);
        free(e);
        e = sig;
    }
    errores_cabeza = NULL;
}

/* Registro de errores semánticos */

void registrarErrorSemantico(int linea, int columna,
                             const char *mensaje, const char *nota) {
    ErrorSemantico *nuevo = (ErrorSemantico *)xmalloc(sizeof(ErrorSemantico));
    nuevo->linea   = linea;
    nuevo->columna = columna;
    nuevo->mensaje = duplicar(mensaje);
    nuevo->nota    = duplicar(nota);   /* duplicar(NULL) -> NULL */
    nuevo->siguiente = NULL;

    /* Inserción al final (el parser recorre el fuente en orden, así
     * los errores ya llegan en orden de línea/columna) */
    if (!errores_cabeza) {
        errores_cabeza = nuevo;
    } else {
        ErrorSemantico *cur = errores_cabeza;
        while (cur->siguiente) cur = cur->siguiente;
        cur->siguiente = nuevo;
    }
}

/* Búsqueda de símbolos */

static Parametro *parametros_en_ambito = NULL;

EntradaTS *buscarSimbolo(const char *nombre) {
    if (parametros_en_ambito) {
        Parametro *p = parametros_en_ambito;
        while (p) {
            if (p->nombre && strcmp(p->nombre, nombre) == 0) {
                static EntradaTS entrada_param;
                entrada_param.nombre = p->nombre;
                entrada_param.categoria = CAT_VARIABLE;
                entrada_param.tipo = p->tipo;
                entrada_param.linea = 0;
                entrada_param.columna = 0;
                entrada_param.parametros = NULL;
                entrada_param.numParametros = 0;
                entrada_param.siguiente = NULL;
                return &entrada_param;
            }
            p = p->siguiente;
        }
    }
    EntradaTS *cur = ts_cabeza;
    while (cur) {
        if (strcmp(cur->nombre, nombre) == 0) return cur;
        cur = cur->siguiente;
    }
    return NULL;
}

/* Inserción de nueva entrada en la lista principal de la TS */

static EntradaTS *crearEntrada(const char *nombre, CategoriaSymbol cat,
                               TipoSimbolo tipo, Parametro *params,
                               int numParams, int linea, int columna) {
    EntradaTS *e    = (EntradaTS *)xmalloc(sizeof(EntradaTS));
    e->nombre       = duplicar(nombre);
    e->categoria    = cat;
    e->tipo         = tipo;
    e->linea        = linea;
    e->columna      = columna;
    e->parametros   = params;
    e->numParametros = numParams;
    e->estaDefinida  = (cat == CAT_FUNCION_DEFINICION) ? 1 : 0;
    e->lineaDefinicion = linea;
    e->colDefinicion   = columna;
    e->siguiente    = NULL;

    /* Agregar al final de la TS principal */
    if (!ts_cabeza) { ts_cabeza = ts_cola = e; }
    else            { ts_cola->siguiente = e; ts_cola = e; }

    return e;
}

/* Inserción de VARIABLE */

EntradaTS *insertarVariable(const char *nombre, TipoSimbolo tipo,
                            int linea, int columna) {
    EntradaTS *existente = buscarSimbolo(nombre);

    if (existente) {
        /* Caso 1: el símbolo existente es una FUNCIÓN */
        if (existente->categoria == CAT_FUNCION_DECLARACION ||
            existente->categoria == CAT_FUNCION_DEFINICION) {

            char msg[256], nota[256];
            snprintf(msg, sizeof(msg),
                     "%d:%d: '%s' redeclarado como un tipo diferente de simbolo",
                     linea, columna, nombre);
            snprintf(nota, sizeof(nota),
                     "Nota: la declaracion previa de '%s' es de tipo '%s': %d:%d",
                     nombre,
                     firmaFuncionStr(existente->tipo,
                                     existente->parametros,
                                     existente->numParametros),
                     existente->linea, existente->columna);
            registrarErrorSemantico(linea, columna, msg, nota);
            return NULL;
        }

        /* Caso 2: ya existe como variable → conflicto de tipos o redeclaración */
        if (!tiposIguales(existente->tipo, tipo)) {
            char msg[256], nota[256];
            snprintf(msg, sizeof(msg),
                     "%d:%d: conflicto de tipos para '%s'; la ultima es de tipo '%s'",
                     linea, columna, nombre, tipoCompletoStr(tipo));
            snprintf(nota, sizeof(nota),
                     "Nota: la declaracion previa de '%s' es de tipo '%s': %d:%d",
                     nombre, tipoCompletoStr(existente->tipo),
                     existente->linea, existente->columna);
            registrarErrorSemantico(linea, columna, msg, nota);
        } else {
            /* mismo tipo -> redeclaración */
            char msg[256], nota[256];
            snprintf(msg, sizeof(msg),
                     "%d:%d: Redeclaracion de '%s'",
                     linea, columna, nombre);
            snprintf(nota, sizeof(nota),
                     "Nota: la declaracion previa de '%s' es de tipo '%s': %d:%d",
                     nombre, tipoCompletoStr(existente->tipo),
                     existente->linea, existente->columna);
            registrarErrorSemantico(linea, columna, msg, nota);
        }
        return NULL; /* no se inserta duplicado */
    }

    /* Sin conflicto: insertar */
    EntradaTS *e = crearEntrada(nombre, CAT_VARIABLE, tipo, NULL, 0, linea, columna);
    registrarVariable(e);
    return e;
}

/* Inserción de FUNCIÓN (prototipo o definición) */

EntradaTS *insertarFuncion(const char *nombre, TipoSimbolo tipoRetorno,
                           Parametro *parametros, int numParametros,
                           CategoriaSymbol categoria,
                           int linea, int columna) {
    EntradaTS *existente = buscarSimbolo(nombre);

    if (existente) {
        /* Caso 1: existe como variable */
        if (existente->categoria == CAT_VARIABLE) {
            char msg[256], nota[256];
            snprintf(msg, sizeof(msg),
                     "%d:%d: '%s' redeclarado como un tipo diferente de simbolo",
                     linea, columna, nombre);
            snprintf(nota, sizeof(nota),
                     "Nota: la declaracion previa de '%s' es de tipo '%s': %d:%d",
                     nombre, tipoCompletoStr(existente->tipo),
                     existente->linea, existente->columna);
            registrarErrorSemantico(linea, columna, msg, nota);
            return NULL;
        }

        /* Caso 2: existe como función.  Verificar consistencia de firma */
        int firmaOK = tiposIguales(existente->tipo, tipoRetorno) &&
                      parametrosIguales(existente->parametros,
                                        existente->numParametros,
                                        parametros, numParametros);

        if (!firmaOK) {
            char *firmaVieja = firmaFuncionStr(existente->tipo,
                                               existente->parametros,
                                               existente->numParametros);
            char *firmaNueva = firmaFuncionStr(tipoRetorno, parametros, numParametros);
            char msg[512], nota[512];
            snprintf(msg, sizeof(msg),
                     "%d:%d: conflicto de tipos para '%s'; la ultima es de tipo '%s'",
                     linea, columna, nombre, firmaNueva);
            snprintf(nota, sizeof(nota),
                     "Nota: la declaracion previa de '%s' es de tipo '%s': %d:%d",
                     nombre, firmaVieja, existente->linea, existente->columna);
            registrarErrorSemantico(linea, columna, msg, nota);
            free(firmaVieja);
            free(firmaNueva);
            return NULL;
        }

        /* Firma compatible. ¿Redefinición de cuerpo? */
        if (categoria == CAT_FUNCION_DEFINICION && existente->estaDefinida) {
            char *firmaVieja = firmaFuncionStr(existente->tipo,
                                               existente->parametros,
                                               existente->numParametros);
            char msg[512], nota[512];
            snprintf(msg, sizeof(msg),
                     "%d:%d: Redefinicion de '%s'",
                     linea, columna, nombre);
            snprintf(nota, sizeof(nota),
                     "Nota: la definicion previa de '%s' es de tipo '%s': %d:%d",
                     nombre, firmaVieja, existente->lineaDefinicion, existente->colDefinicion);
            registrarErrorSemantico(linea, columna, msg, nota);
            free(firmaVieja);
            return NULL;
        }

        if (categoria == CAT_FUNCION_DECLARACION) {
            /* Prototipo redundante: no se duplica en el reporte */
            return existente;
        }

        if (categoria == CAT_FUNCION_DEFINICION && !existente->estaDefinida) {
            existente->estaDefinida = 1;
            existente->lineaDefinicion = linea;
            existente->colDefinicion = columna;
            EntradaTS *e = crearEntrada(nombre, categoria, tipoRetorno,
                                        parametros, numParametros, linea, columna);
            registrarFuncionEnLista(e);
            return e;
        }

        EntradaTS *e = crearEntrada(nombre, categoria, tipoRetorno,
                                    parametros, numParametros, linea, columna);
        registrarFuncionEnLista(e);
        return e;
    }

    /* Sin conflicto: insertar */
    EntradaTS *e = crearEntrada(nombre, categoria, tipoRetorno,
                                parametros, numParametros, linea, columna);
    registrarFuncionEnLista(e);
    return e;
}

void abrirAmbitoFuncion(Parametro *params) {
    parametros_en_ambito = params;
}

void cerrarAmbitoFuncion(void) {
    parametros_en_ambito = NULL;
}

/* Verificación de uso de identificador en expresión */

EntradaTS *verificarUsoIdentificador(const char *nombre, int linea, int columna) {
    EntradaTS *e = buscarSimbolo(nombre);
    if (!e) {
        char msg[256];
        if (e && (e->categoria == CAT_FUNCION_DECLARACION ||
                  e->categoria == CAT_FUNCION_DEFINICION)) {
            snprintf(msg, sizeof(msg),
                     "%d:%d: Funcion '%s' sin declarar", linea, columna, nombre);
        } else {
            snprintf(msg, sizeof(msg),
                     "%d:%d: '%s' sin declarar", linea, columna, nombre);
        }
        registrarErrorSemantico(linea, columna, msg, NULL);
    }
    return e;
}

/* Verificación de multiplicación (*) */

TipoBase verificarMultiplicacion(TipoBase izq, TipoBase der,
                                 int linea, int columna) {
    /* Si alguno es puntero/cadena -> error */
    if (esPuntero(izq) || esPuntero(der)) {
        char msg[256];
        snprintf(msg, sizeof(msg),
                 "%d:%d: Operandos invalidos del operador binario * "
                 "(tienen '%s' y '%s')",
                 linea, columna,
                 tipoBaseStr(izq), tipoBaseStr(der));
        registrarErrorSemantico(linea, columna, msg, NULL);
        return TIPO_DESCONOCIDO;
    }
    /* Promoción numérica básica */
    if (izq == TIPO_DOUBLE || der == TIPO_DOUBLE) return TIPO_DOUBLE;
    if (izq == TIPO_FLOAT  || der == TIPO_FLOAT)  return TIPO_FLOAT;
    if (izq == TIPO_UNSIGNED_LONG || der == TIPO_UNSIGNED_LONG) return TIPO_UNSIGNED_LONG;
    if (izq == TIPO_LONG   || der == TIPO_LONG)   return TIPO_LONG;
    if (izq == TIPO_UNSIGNED_INT || der == TIPO_UNSIGNED_INT) return TIPO_UNSIGNED_INT;
    return TIPO_INT;
}

/* Impresión del reporte */

void imprimirVariables(void) {
    printf("* Listado de variables declaradas (tipo de dato y numero de linea):\n");
    if (cant_variables == 0) {
        printf("-\n");
        return;
    }
    for (int i = 0; i < cant_variables; i++) {
        EntradaTS *e = lista_variables[i];
        printf("%s: %s, linea %d, columna %d\n",
               e->nombre, tipoCompletoStr(e->tipo), e->linea, e->columna);
    }
}

void imprimirFunciones(void) {
    printf("\n* Listado de funciones declaradas y definidas:\n");
    if (cant_funciones == 0) {
        printf("-\n");
        return;
    }
    for (int i = 0; i < cant_funciones; i++) {
        EntradaTS *e = lista_funciones[i];
        const char *catStr = (e->categoria == CAT_FUNCION_DEFINICION)
                             ? "definicion" : "declaracion";

        /* Construir cadena de parámetros */
        char params_buf[512] = "";
        if (e->numParametros == 0) {
            snprintf(params_buf, sizeof(params_buf), "void");
        } else {
            size_t pos = 0;
            Parametro *p = e->parametros;
            int idx = 0;
            while (p) {
                if (idx > 0)
                    pos += (size_t)snprintf(params_buf + pos,
                                            sizeof(params_buf) - pos, ", ");
                if (p->nombre)
                    pos += (size_t)snprintf(params_buf + pos,
                                            sizeof(params_buf) - pos,
                                            "%s %s",
                                            tipoCompletoStr(p->tipo), p->nombre);
                else
                    pos += (size_t)snprintf(params_buf + pos,
                                            sizeof(params_buf) - pos,
                                            "%s", tipoCompletoStr(p->tipo));
                p = p->siguiente;
                idx++;
            }
        }

        printf("%s: %s, input: %s, retorna: %s, linea %d\n",
               e->nombre, catStr, params_buf,
               tipoBaseStr(e->tipo.base), e->linea);
    }
}

void imprimirErroresSemanticos(void) {
    printf("\n* Listado de errores semanticos:\n");
    if (!errores_cabeza) {
        printf("-\n");
        return;
    }
    ErrorSemantico *e = errores_cabeza;
    while (e) {
        /* El mensaje ya incluye "L:C: texto" */
        printf("%s\n", e->mensaje);
        if (e->nota) printf("%s\n", e->nota);
        e = e->siguiente;
    }
}
