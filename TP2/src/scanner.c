#include "scanner.h"


/* Decimales */
DecimalConst *dec_list = NULL;
size_t dec_n = 0, dec_cap = 0;
long sum_decimal = 0;

/* Octales */
NonDecimalConst *oct_list = NULL;
size_t oct_n = 0, oct_cap = 0;

/* Hexadecimales */
NonDecimalConst *hex_list = NULL;
size_t hex_n = 0, hex_cap = 0;

/* Reales */
RealConst *real_list = NULL;
size_t real_n = 0, real_cap = 0;

/* Caracteres */
CharConst *char_list = NULL;
size_t char_n = 0, char_cap = 0;

Str *strs = NULL;
size_t strs_n = 0, strs_cap = 0;
int str_order = 0;

/*Palabras reservadas*/
Reservada *reservadas = NULL;
size_t reservadas_n = 0, reservadas_cap = 0;

/* Operadores y puntuacion */
Simbolo *s_list = NULL;
size_t s_n = 0, s_cap = 0;

/* No reconocidos */
NonReco *unrec_list = NULL;
size_t unrec_n = 0, unrec_cap = 0;

Identificador *id_list = NULL;
size_t id_n = 0, id_cap = 0;

/* Duplica una cadena (strdup no es C estandar) */
char *dup_str(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = (char *) malloc(n);
    if (p == NULL) { fprintf(stderr, "Error: memoria insuficiente\n"); exit(1); }
    strcpy(p, s);
    return p;
}

/* Hace crecer el arreglo dinamico cuando se llena */
#define GROW(arr, n, cap, type)                                              \
    do {                                                                     \
        if ((n) == (cap)) {                                                  \
            (cap) = (cap) ? (cap) * 2 : 16;                                  \
            (arr) = (type *) realloc((arr), (cap) * sizeof(type));           \
            if ((arr) == NULL) {                                             \
                fprintf(stderr, "Error: memoria insuficiente\n"); exit(1);   \
            }                                                                \
        }                                                                    \
    } while (0)


void add_decimal(const char *s) {
    GROW(dec_list, dec_n, dec_cap, DecimalConst);
    dec_list[dec_n].text = dup_str(s);
    dec_list[dec_n].valor = strtol(s, NULL, 10);
    sum_decimal += dec_list[dec_n].valor;
    dec_n++;
}

void add_octal(const char *s) {
    GROW(oct_list, oct_n, oct_cap, NonDecimalConst);
    oct_list[oct_n].original_text = dup_str(s);
    oct_list[oct_n].decimal_value = strtol(s, NULL, 8);
    oct_n++;
}

void add_hexadecimal(const char *s) {
    GROW(hex_list, hex_n, hex_cap, NonDecimalConst);
    hex_list[hex_n].original_text = dup_str(s);
    hex_list[hex_n].decimal_value = strtol(s, NULL, 16);
    hex_n++;
}

void agregar_real(const char *s, double parte_entera, double mantisa) {
    GROW(real_list, real_n, real_cap, RealConst);
    real_list[real_n].original_text = dup_str(s);
    real_list[real_n].parte_entera = parte_entera;
    real_list[real_n].mantisa = mantisa;
    real_n++;
}

void agregar_char(const char *s) {
    GROW(char_list, char_n, char_cap, CharConst);
    char_list[char_n].original_text = dup_str(s);
    char_n++;
}
void add_operador_o_puntuacion(const char *s) {
    
    for (size_t i = 0; i < s_n; i++) {
        if (strcmp(s_list[i].simbolo, s) == 0) {
            s_list[i].contador++; 
            return; 
        }   
    }
    /* Si no existe, lo agrega */
    if (s_n >= s_cap) {
        s_cap = (s_cap == 0) ? 10 : s_cap * 2;
        s_list = realloc(s_list, s_cap * sizeof(Simbolo));
    }
    s_list[s_n].simbolo = dup_str(s);
    s_list[s_n].contador = 1;
    s_n++;
}

void imprimir_operadores_y_puntuacion(void) {
    printf("\n* Listado de operadores/caracteres de puntuación:\n");

    if (s_n == 0) {
        printf("-\n");
        return;
    }

    for (size_t i = 0; i < s_n; i++) {
        if (s_list[i].contador == 1)
            printf("%s: aparece 1 vez\n", s_list[i].simbolo);
        else
            printf("%s: aparece %d veces\n", s_list[i].simbolo, s_list[i].contador);
    }
}

void add_reservada(const char *palabra, CategoriaReservada categoria, int linea, int columana) {
    GROW(reservadas, reservadas_n, reservadas_cap, Reservada);
    reservadas[reservadas_n].palabra = dup_str(palabra);
    reservadas[reservadas_n].categoria = categoria;
    reservadas[reservadas_n].linea = linea;
    reservadas[reservadas_n].columna = columana;

    reservadas_n++;
}

void add_nonreco(const char *s, int linea, int col) {
    GROW(unrec_list, unrec_n, unrec_cap, NonReco);
    unrec_list[unrec_n].text = dup_str(s);
    unrec_list[unrec_n].linea = linea;
    unrec_list[unrec_n].columna = col;
    unrec_n++;
}

void add_identificador(const char *s){
    // caso de que ya existe:
     for (size_t i = 0; i < id_n; i++) {
        if (strcmp(id_list[i].nombre, s) == 0) {
            id_list[i].contador++;
            return;
        }
    }
    // si no existe:
    GROW(id_list, id_n, id_cap, Identificador);
    id_list[id_n].nombre = dup_str(s);
    id_list[id_n].contador = 1;
    id_n++;
}

// Funcion para ordenar alfabeticamente por nombre (para los IDENTIFICADORES)
int cmp_identificador(const void *a, const void *b) {
    const Identificador *ia = (const Identificador *) a;
    const Identificador *ib = (const Identificador *) b;
    return strcmp(ia->nombre, ib->nombre);
}

void add_string(const char *s) {
      GROW(strs, strs_n, strs_cap, Str);
      strs[strs_n].text = dup_str(s);
      strs[strs_n].len = (int) strlen(s) - 2; /* sin las comillas */
      strs[strs_n].order = str_order++;
      strs_n++;
  }

int cmp_str(const void *a, const void *b) {
      const Str *x = (const Str *) a;
      const Str *y = (const Str *) b;
      if (x->len != y->len) return x->len - y->len;
      return x->order - y->order;
  }


void imprimir_no_reconocidos(void) {
    printf("\n* Listado de cadenas no reconocidas:\n");
    if (unrec_n == 0) {
        printf("-\n");
        return;
    }

    for (size_t i = 0; i < unrec_n; i++) {
        printf("%s: linea %d, columna %d\n",
               unrec_list[i].text,
               unrec_list[i].linea,
               unrec_list[i].columna);
    }
}

void imprimir_cadenas(void) {

     printf("\n* Listado de literales cadena encontrados:\n");
      if (strs_n == 0) {
          printf("-\n");
      } else {
          qsort(strs, strs_n, sizeof(Str), cmp_str);
          for (int i = 0; i < strs_n; i++)
              printf("%s: longitud %d\n", strs[i].text, strs[i].len);
      }
}

void imprimir_constantes(void) {

    // Listado de constantes decimales

    printf("\n* Listado de constantes enteras decimales:\n");
    if (dec_n == 0) {
        printf("-\n");
    } else {
        for (size_t i = 0; i < dec_n; i++) {
            printf("%s: valor %ld\n", 
                dec_list[i].text, 
                dec_list[i].valor);
        }

        printf("Total acumulado de sumar todas las constantes decimales: %ld\n", 
            sum_decimal);
    }

    // Listado de constantes hexadecimales

    printf("\n* Listado de constantes enteras hexadecimales:\n");
    if (hex_n == 0) {
        printf("-\n");
    } else {
        for (size_t i = 0; i < hex_n; i++) {
            printf("%s: valor entero decimal %ld\n", 
                hex_list[i].original_text, 
                hex_list[i].decimal_value);
        }
    } 

    // Listado de constantes octales

    printf("\n* Listado de constantes enteras octales:\n");
    if (oct_n == 0) {
        printf("-\n");
    } else {
        for (size_t i = 0; i < oct_n; i++) {
            printf("%s: valor entero decimal %ld\n", 
                oct_list[i].original_text, 
                oct_list[i].decimal_value);
        }
    }

    // Listado de constantes reales

    printf("\n* Listado de constantes reales:\n");
    if (real_n == 0) {
        printf("-\n");
    } else {
        for (size_t i = 0; i < real_n; i++) {
            printf("%s: parte entera %.6f, mantisa %.6f\n", 
                real_list[i].original_text, 
                real_list[i].parte_entera, 
                real_list[i].mantisa);
        }
    }

    // Listado de caracteres

    printf("\n* Listado de constantes caracter enumerados:\n");
    if (char_n == 0) {
        printf("-\n");
    } else {
        for (size_t i = 0; i < char_n; i++) {
            printf("%zu) %s\n", i + 1, char_list[i].original_text);
        }
    }
}

void imprimir_identificadores(void) {
    printf("* Listado de identificadores encontrados:\n");

    if (id_n == 0) {
        printf("-\n");
        return;
    }

    qsort(id_list, id_n, sizeof(Identificador), cmp_identificador);

    for (size_t i = 0; i < id_n; i++) {
        if (id_list[i].contador == 1)
            printf("%s: aparece 1 vez\n", id_list[i].nombre);
        else
            printf("%s: aparece %d veces\n", id_list[i].nombre, id_list[i].contador);
    }
}

void imprimir_reservadas(void) {
    CategoriaReservada categoria [] = {
        CLASE_ALMACENAMIENTO,
        ESPECIFICADOR_TIPO,
        CALIFICADOR_TIPO,
        STRUCT_UNION,
        ENUMERACION,
        ETIQUETA,
        SELECCION,
        ITERACION,
        SALTO,
        UNARIO  
    };

    const char *titulos [] = {
        "clase de almacenamiento",
        "especificadores de tipo",
        "calificadores de tipo",
        "struct o union",
        "enumeracion",
        "etiqueta",
        "seleccion",
        "iteracion",
        "salto",
        "unario"
    };

    for (int i = 0 ; i < 10; i++) {
        int found = 0 ; 

        printf ("\n* Listado de palabras reservadas (%s):\n", titulos [i]);

        for (size_t j = 0 ; j < reservadas_n; j++) {
            if (reservadas[j].categoria == categoria[i]) {
                printf("%s: linea %d, columna %d\n", 
                    reservadas[j].palabra, 
                    reservadas[j].linea, 
                    reservadas[j].columna);
                found = 1;
            }
        }
        if (!found) {
            printf("-\n");
        }
    }
}

void imprimir_listas (void) {
    imprimir_identificadores();
    imprimir_cadenas();
    imprimir_reservadas();
    imprimir_constantes();
    imprimir_operadores_y_puntuacion();
    imprimir_no_reconocidos();
}