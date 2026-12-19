#include "main.h"


int main(int argc, char *argv[]) {
    
    if (argc < 2) {
        printf("Uso: %s <ARCHIVO_ENTRADA> [...]\n", argv[0]);
        return EXIT_FAILURE;
    }
    
    FILE *entrada = fopen(argv[1], "r");
    if (entrada == NULL){
        printf("%s: Error al intentar abrir el archivo: %s\n", argv[1], strerror(errno));
        return EXIT_FAILURE;
    }
    



    scanner(entrada, stdout);
    fclose(entrada);
    return EXIT_SUCCESS;
}

e_Estado tabla_transiciones[CANT_ESTADOS][CANT_COLUMNAS] = {
                 /*   0   */ /* OCTAL */ /* NUM */ /* xX */ /* HEXA */ /* Otro */ 
        /* Q0 */   {    Q1   ,    Q4    ,   Q4   ,  ERROR,   ERROR ,   ERROR },
        /* Q1 */   {    Q2   ,    Q2    ,  ERROR ,   Q3  ,   ERROR ,   ERROR },
        /* Q2 */   {    Q2   ,    Q2    ,  ERROR ,  ERROR ,   ERROR ,   ERROR },
        /* Q3 */   {    Q5   ,    Q5    ,   Q5   ,  ERROR ,    Q5  ,   ERROR },
        /* Q4 */   {    Q4   ,    Q4    ,   Q4   ,  ERROR ,   ERROR ,   ERROR },
        /* Q5 */   {    Q5   ,    Q5    ,   Q5   ,  ERROR ,    Q5  ,   ERROR },
        /* ERROR */{   ERROR ,   ERROR   , ERROR  ,  ERROR ,   ERROR ,   ERROR }
    };

e_Columna caracter_a_columna(int c) {
    if (c == '0') {
        return CERO;
    } 
    // Compruebo si es un dígito del 1 al 7
    else if (c >= '1' && c <= '7') { 
        return OCTAL;
    } // Si es 8 o 9 ya no es octal, es num
    else if (c == '8' || c == '9'){
        return NUM;
    }
    // Compruebo si es el prefijo hexadecimal
    else if (c == 'x' || c == 'X') {
        return xX;
    } 
    // Compruebo si es una letra hexadecimal (A-F, a-f)
    // isxdigit devuelve verdadero para 0-9 y a-f/A-F
    else if (isxdigit(c)) {
        return HEXA;
    } 
    // Cualquier otro caracter 
    else {
        return Otro;
    }
}

void fin_de_cadena(e_Estado estado, FILE *archivo_salida) {
   
    switch (estado) {
        case Q1:
        case Q2:
            // El estado Q1 es el '0' solo y Q2 son dígitos 0-7
            fprintf(archivo_salida, " OCTAL\n");
            break;
            
        case Q4:
            // El estado Q4 representa la rama de números que empiezan con 1-9
            fprintf(archivo_salida, " DECIMAL\n");
            break;
            
        case Q5:
            // El estado Q5 es el estado de aceptación tras 0x + dígitos hexa
            fprintf(archivo_salida, " HEXADECIMAL\n");
            break;
            
        default:
            // Cualquier otro estado (Q0 inicial, Q3 prefijo incompleto o ERROR)
            fprintf(archivo_salida, " NO RECONOCIDA\n");
            break;
    }
}

void scanner(FILE *entrada, FILE *salida) {
    int c;
    e_Estado estado_actual = ESTADO_INICIAL;

    while((c = fgetc(entrada)) != EOF) {
        if (c == '\n' || c == '\r') {
            continue;
        }

        if (c != CENTINELA) {
            fputc(c, salida);
            estado_actual = tabla_transiciones[estado_actual][caracter_a_columna(c)];
        }
        else {
            fin_de_cadena(estado_actual, salida);
            estado_actual = ESTADO_INICIAL;
        }
    }

    // Evita imprimir NO RECONOCIDA en archivo vacío
    if (estado_actual != ESTADO_INICIAL) {
        fin_de_cadena(estado_actual, salida);
    }
}
