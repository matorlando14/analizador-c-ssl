/* En los archivos (*.c) se pueden poner tanto DECLARACIONES como DEFINICIONES de C, así como directivas de preprocesador */
/* Recordar solamente indicar archivos *.h en las directivas de preprocesador #include, nunca archivos *.c */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "general.h"



extern YYLTYPE yylloc;

static Variable *listaVariables = NULL;
static Variable *ultimaVariable = NULL;

static Funcion *listaFunciones = NULL;
static Funcion *ultimaFuncion = NULL;

static Sentencia *listaSentencias = NULL;
static Sentencia *ultimaSentencia = NULL;


void pausa(void)
{
    printf("Presione ENTER para continuar...\n");
    getchar();
}

void inicializarUbicacion(void)
{
    yylloc.first_line = yylloc.last_line = INICIO_CONTEO_LINEA;
    yylloc.first_column = yylloc.last_column = INICIO_CONTEO_COLUMNA;
}

void reinicializarUbicacion(void)
{
    yylloc.first_line = yylloc.last_line;
    yylloc.first_column = yylloc.last_column;
}

/* Copia una cadena reservando memoria */
static char *copiarCadena(const char *cadena)
{
    char *copia;

    copia = (char *)malloc(strlen(cadena) + 1);

    if (copia != NULL)
    {
        strcpy(copia, cadena);
    }

    return copia;
}

/* Agrega una variable a la lista */
void agregarVariable(const char *nombre, const char *tipo, int linea)
{
    Variable *nueva;

    nueva = (Variable *)malloc(sizeof(Variable));

    if (nueva == NULL)
    {
        return;
    }

    nueva->nombre = copiarCadena(nombre);
    nueva->tipo = copiarCadena(tipo);
    nueva->linea = linea;
    nueva->siguiente = NULL;

    if (listaVariables == NULL)
    {
        listaVariables = nueva;
    }
    else
    {
        ultimaVariable->siguiente = nueva;
    }

    ultimaVariable = nueva;
}

void agregarSentencia(const char *tipo, int linea, int columna)
{
    Sentencia *nueva;
    Sentencia *actual;
    
    nueva = (Sentencia *) malloc(sizeof(Sentencia));

    if (nueva == NULL) {
        return;
    }

    nueva->tipo = copiarCadena(tipo);
    nueva->linea = linea;
    nueva->columna = columna;
    nueva->siguiente = NULL;

    if (listaSentencias == NULL){
        listaSentencias = nueva;
        ultimaSentencia = nueva;
        return;
    }

    if (linea < listaSentencias->linea || (linea == listaSentencias->linea && columna < listaSentencias->columna)) {
        nueva->siguiente = listaSentencias;
        listaSentencias = nueva;
        return;
    }

    actual = listaSentencias;

    while (actual->siguiente != NULL && (actual->siguiente->linea < linea || (actual->siguiente->linea == linea && actual->siguiente->columna <= columna)))
    {
        actual = actual->siguiente;
    }

    nueva->siguiente = actual->siguiente;
    actual->siguiente = nueva;

    if (nueva->siguiente == NULL){
        ultimaSentencia = nueva;
    }
}

/* Imprime las variables en el orden en que fueron declaradas */
void imprimirVariables(void)
{
    Variable *actual;

    actual = listaVariables;

    if (actual == NULL)
    {
        printf("-\n");
        return;
    }

    while (actual != NULL)
    {
        printf("%s: %s, linea %d\n",
               actual->nombre,
               actual->tipo,
               actual->linea);

        actual = actual->siguiente;
    }
}

void imprimirSentencias(void)
{
    Sentencia *actual;

    actual = listaSentencias;

    if (actual == NULL)
    {
        printf("-\n");
        return;
    }

    while (actual != NULL)
    {
        printf("%s: linea %d, columna %d\n",
               actual->tipo,
               actual->linea,
               actual->columna);

        actual = actual->siguiente;
    }
}

/* Libera la memoria de la lista */
void liberarVariables(void)
{
    Variable *actual;
    Variable *siguiente;

    actual = listaVariables;

    while (actual != NULL)
    {
        siguiente = actual->siguiente;

        free(actual->nombre);
        free(actual->tipo);
        free(actual);

        actual = siguiente;
    }

    listaVariables = NULL;
    ultimaVariable = NULL;
}


/* Crea un parametro */
Parametro *crearParametro(const char *nombre, const char *tipo)
{
    Parametro *nuevo;

    nuevo = (Parametro *)malloc(sizeof(Parametro));

    if (nuevo == NULL)
    {
        return NULL;
    }

    if (nombre != NULL)
    {
        nuevo->nombre = copiarCadena(nombre);
    }
    else
    {
        nuevo->nombre = NULL;
    }

    nuevo->tipo = copiarCadena(tipo);
    nuevo->siguiente = NULL;

    return nuevo;
}

/* Agrega una funcion a la lista */
void agregarFuncion(const char *nombre,
                    const char *tipoRetorno,
                    const char *tipoFuncion,
                    int linea,
                    Parametro *parametros)
{
    Funcion *nueva;

    nueva = (Funcion *)malloc(sizeof(Funcion));

    if (nueva == NULL)
    {
        return;
    }

    nueva->nombre = copiarCadena(nombre);
    nueva->tipoRetorno = copiarCadena(tipoRetorno);
    nueva->tipoFuncion = copiarCadena(tipoFuncion);
    nueva->linea = linea;
    nueva->parametros = parametros;
    nueva->siguiente = NULL;

    if (listaFunciones == NULL)
    {
        listaFunciones = nueva;
    }
    else
    {
        ultimaFuncion->siguiente = nueva;
    }

    ultimaFuncion = nueva;
}

/* Imprime las funciones en el orden en que fueron declaradas/definidas */
void imprimirFunciones(void)
{
    Funcion *actual;
    Parametro *parametro;

    actual = listaFunciones;

    if (actual == NULL)
    {
        printf("-\n");
        return;
    }

    while (actual != NULL)
    {
        printf("%s: %s, input: ",
               actual->nombre,
               actual->tipoFuncion);

        if (actual->parametros == NULL)
        {
            printf("void");
        }
        else
        {
            parametro = actual->parametros;

            while (parametro != NULL)
            {
                if (parametro->tipo != NULL)
                {
                    printf("%s", parametro->tipo);
                }

                if (parametro->nombre != NULL)
                {
                    printf(" %s", parametro->nombre);
                }

                if (parametro->siguiente != NULL)
                {
                    printf(", ");
                }

                parametro = parametro->siguiente;
            }
        }

        printf(", retorna: %s, linea %d\n",
               actual->tipoRetorno,
               actual->linea);

        actual = actual->siguiente;
    }
}

/* Libera la lista de funciones y sus parametros */
void liberarFunciones(void)
{
    Funcion *actual;
    Funcion *siguienteFuncion;
    Parametro *parametro;
    Parametro *siguienteParametro;

    actual = listaFunciones;

    while (actual != NULL)
    {
        siguienteFuncion = actual->siguiente;

        parametro = actual->parametros;

        while (parametro != NULL)
        {
            siguienteParametro = parametro->siguiente;

            free(parametro->nombre);
            free(parametro->tipo);
            free(parametro);

            parametro = siguienteParametro;
        }

        free(actual->nombre);
        free(actual->tipoRetorno);
        free(actual->tipoFuncion);
        free(actual);

        actual = siguienteFuncion;
    }

    listaFunciones = NULL;
    ultimaFuncion = NULL;
}

void liberarSentencias(void)
{
    Sentencia *actual;
    Sentencia *siguiente;

    actual = listaSentencias;

    while (actual != NULL)
    {
        siguiente = actual->siguiente;

        free(actual->tipo);
        free(actual);

        actual = siguiente;
    }

    listaSentencias = NULL;
    ultimaSentencia = NULL;
}

/* ------------ Estructuras sintacticas no reconocidas ------------ */

static EstructuraInvalida *listaEstructurasInvalidas = NULL;
static EstructuraInvalida *ultimaEstructuraInvalida = NULL;

/* Texto original de la estructura que se esta analizando */
static char *textoEstructura = NULL;
static size_t longitudTexto = 0;
static size_t capacidadTexto = 0;

/* Indica que el proximo lexema inicia una estructura nueva */
static int comienzaEstructuraNueva = 0;

/* Los ';' que separan las partes de un for no cierran la estructura */
static int profundidadParentesis = 0;

/* Error sintactico ya detectado por yyerror pero todavia no registrado */
static int hayErrorSintactico = 0;
static int lineaDelError = 0;

/* Descarta el texto acumulado conservando el buffer ya reservado */
static void vaciarTextoEstructura(void)
{
    longitudTexto = 0;

    if (textoEstructura != NULL)
    {
        textoEstructura[0] = '\0';
    }
}

/* Anexa texto al final de un buffer dinamico, ampliandolo cuando hace falta */
static void anexarEnBuffer(char **buffer, size_t *longitud, size_t *capacidad,
                           const char *texto)
{
    size_t longitudTextoNuevo;
    size_t espacioNecesario;
    char *ampliado;

    longitudTextoNuevo = strlen(texto);
    espacioNecesario = *longitud + longitudTextoNuevo + 1;

    if (espacioNecesario > *capacidad)
    {
        ampliado = (char *)realloc(*buffer, espacioNecesario * 2);

        if (ampliado == NULL)
        {
            return;
        }

        *buffer = ampliado;
        *capacidad = espacioNecesario * 2;
    }

    memcpy(*buffer + *longitud, texto, longitudTextoNuevo + 1);

    *longitud += longitudTextoNuevo;
}

/* Copia el texto colapsando los espacios para que la estructura ocupe una sola linea */
static char *copiarTextoNormalizado(const char *texto)
{
    char *normalizado;
    size_t posicion;
    size_t indice;
    int huboEspacio;

    normalizado = (char *)malloc(strlen(texto) + 1);

    if (normalizado == NULL)
    {
        return NULL;
    }

    posicion = 0;
    huboEspacio = 0;

    for (indice = 0; texto[indice] != '\0'; indice++)
    {
        if (isspace((unsigned char)texto[indice]))
        {
            huboEspacio = 1;
            continue;
        }

        if (huboEspacio && posicion > 0)
        {
            normalizado[posicion] = ' ';
            posicion++;
        }

        huboEspacio = 0;

        normalizado[posicion] = texto[indice];
        posicion++;
    }

    normalizado[posicion] = '\0';

    return normalizado;
}

/* Acumula cada lexema leido por el scanner para reconstruir la estructura en curso */
void acumularTextoEstructura(const char *lexema)
{
    if (comienzaEstructuraNueva && !hayErrorSintactico)
    {
        vaciarTextoEstructura();
    }

    comienzaEstructuraNueva = 0;

    anexarEnBuffer(&textoEstructura, &longitudTexto, &capacidadTexto, lexema);

    if (strcmp(lexema, "(") == 0)
    {
        profundidadParentesis++;
    }
    else if (strcmp(lexema, ")") == 0)
    {
        if (profundidadParentesis > 0)
        {
            profundidadParentesis--;
        }
    }

    /* Un ';' fuera de parentesis o una llave cierran la estructura en curso */
    if (strcmp(lexema, "{") == 0 || strcmp(lexema, "}") == 0 ||
        (strcmp(lexema, ";") == 0 && profundidadParentesis == 0))
    {
        comienzaEstructuraNueva = 1;
    }
}

/* Indica si hay un error sintactico todavia sin recuperar */
int hayErrorSintacticoPendiente(void)
{
    return hayErrorSintactico;
}

/* Deja constancia del error informado por yyerror hasta que el parser se recupere */
void marcarErrorSintactico(int linea)
{
    if (hayErrorSintactico)
    {
        return;
    }

    hayErrorSintactico = 1;
    lineaDelError = linea;
}

/* Agrega a la lista la estructura que el parser acaba de descartar */
void registrarEstructuraInvalida(void)
{
    EstructuraInvalida *nueva;
    char *texto;

    if (!hayErrorSintactico)
    {
        return;
    }

    texto = copiarTextoNormalizado(textoEstructura != NULL ? textoEstructura : "");

    hayErrorSintactico = 0;
    comienzaEstructuraNueva = 0;
    profundidadParentesis = 0;
    vaciarTextoEstructura();

    if (texto == NULL || texto[0] == '\0')
    {
        free(texto);
        return;
    }

    nueva = (EstructuraInvalida *)malloc(sizeof(EstructuraInvalida));

    if (nueva == NULL)
    {
        free(texto);
        return;
    }

    nueva->texto = texto;
    nueva->linea = lineaDelError;
    nueva->siguiente = NULL;

    if (listaEstructurasInvalidas == NULL)
    {
        listaEstructurasInvalidas = nueva;
    }
    else
    {
        ultimaEstructuraInvalida->siguiente = nueva;
    }

    ultimaEstructuraInvalida = nueva;
}

/* Imprime las estructuras en el orden en que fueron detectadas */
void imprimirEstructurasInvalidas(void)
{
    EstructuraInvalida *actual;

    actual = listaEstructurasInvalidas;

    if (actual == NULL)
    {
        printf("-\n");
        return;
    }

    while (actual != NULL)
    {
        printf("\"%s\": linea %d\n",
               actual->texto,
               actual->linea);

        actual = actual->siguiente;
    }
}

/* Libera la lista y el buffer de texto */
void liberarEstructurasInvalidas(void)
{
    EstructuraInvalida *actual;
    EstructuraInvalida *siguiente;

    actual = listaEstructurasInvalidas;

    while (actual != NULL)
    {
        siguiente = actual->siguiente;

        free(actual->texto);
        free(actual);

        actual = siguiente;
    }

    listaEstructurasInvalidas = NULL;
    ultimaEstructuraInvalida = NULL;

    free(textoEstructura);

    textoEstructura = NULL;
    longitudTexto = 0;
    capacidadTexto = 0;
    comienzaEstructuraNueva = 0;
    profundidadParentesis = 0;
    hayErrorSintactico = 0;
    lineaDelError = 0;
}

/* ------------------------------------------------------------------------ */
/* Cadenas no reconocidas lexicamente                                         */
/* ------------------------------------------------------------------------ */

static CadenaNoReconocida *listaCadenas = NULL;
static CadenaNoReconocida *ultimaCadena = NULL;

/* Cadena que se acumula desde el primer caracter invalido hasta el proximo
   espacio, tabulador o fin de linea */
static char *cadenaEnCurso = NULL;
static size_t longitudCadena = 0;
static size_t capacidadCadena = 0;

static int hayCadenaEnCurso = 0;
static int lineaCadena = 0;
static int columnaCadena = 0;

/* Descarta la cadena acumulada conservando el buffer ya reservado */
static void vaciarCadenaEnCurso(void)
{
    longitudCadena = 0;

    if (cadenaEnCurso != NULL)
    {
        cadenaEnCurso[0] = '\0';
    }
}

/* Agrega una cadena no reconocida a la lista */
void agregarCadenaNoReconocida(const char *texto, int linea, int columna)
{
    CadenaNoReconocida *nueva;

    nueva = (CadenaNoReconocida *)malloc(sizeof(CadenaNoReconocida));

    if (nueva == NULL)
    {
        return;
    }

    nueva->texto = copiarCadena(texto);
    nueva->linea = linea;
    nueva->columna = columna;
    nueva->siguiente = NULL;

    if (listaCadenas == NULL)
    {
        listaCadenas = nueva;
    }
    else
    {
        ultimaCadena->siguiente = nueva;
    }

    ultimaCadena = nueva;
}

/* Abre una cadena nueva a partir del primer caracter que el scanner no reconocio */
void iniciarCadenaNoReconocida(const char *texto, int linea, int columna)
{
    finalizarCadenaNoReconocida();

    hayCadenaEnCurso = 1;
    lineaCadena = linea;
    columnaCadena = columna;

    anexarEnBuffer(&cadenaEnCurso, &longitudCadena, &capacidadCadena, texto);
}

/* Suma al acumulado el resto de la cadena que se descarta en la recuperacion lexica */
void continuarCadenaNoReconocida(const char *texto)
{
    if (!hayCadenaEnCurso)
    {
        return;
    }

    anexarEnBuffer(&cadenaEnCurso, &longitudCadena, &capacidadCadena, texto);
}

/* Cierra la cadena acumulada y la registra en la lista */
void finalizarCadenaNoReconocida(void)
{
    if (!hayCadenaEnCurso)
    {
        return;
    }

    hayCadenaEnCurso = 0;

    if (cadenaEnCurso != NULL && cadenaEnCurso[0] != '\0')
    {
        agregarCadenaNoReconocida(cadenaEnCurso, lineaCadena, columnaCadena);
    }

    vaciarCadenaEnCurso();
}

/* Imprime las cadenas en el orden en que fueron encontradas */
void imprimirCadenasNoReconocidas(void)
{
    CadenaNoReconocida *actual;

    actual = listaCadenas;

    if (actual == NULL)
    {
        printf("-\n");
        return;
    }

    while (actual != NULL)
    {
        printf("%s: linea %d, columna %d\n",
               actual->texto,
               actual->linea,
               actual->columna);

        actual = actual->siguiente;
    }
}

/* Libera la lista y el buffer de texto */
void liberarCadenasNoReconocidas(void)
{
    CadenaNoReconocida *actual;
    CadenaNoReconocida *siguiente;

    actual = listaCadenas;

    while (actual != NULL)
    {
        siguiente = actual->siguiente;

        free(actual->texto);
        free(actual);

        actual = siguiente;
    }

    listaCadenas = NULL;
    ultimaCadena = NULL;

    free(cadenaEnCurso);

    cadenaEnCurso = NULL;
    longitudCadena = 0;
    capacidadCadena = 0;
    hayCadenaEnCurso = 0;
    lineaCadena = 0;
    columnaCadena = 0;
}
