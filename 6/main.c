#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ============================================================================
// ESTRUCTURAS DEL ÁRBOL BINARIO DE EXPRESIÓN (Punto 1)
// ============================================================================
typedef enum { NODO_OPERANDO, NODO_UNION, NODO_CONCAT, NODO_KLEENE } TipoNodo;

typedef struct Nodo {
    TipoNodo tipo;
    char valor;
    struct Nodo *izquierdo;
    struct Nodo *derecho;
} Nodo;

Nodo* crear_nodo_operando(char caracter) {
    Nodo* nuevo = (Nodo*)malloc(sizeof(Nodo));
    if (!nuevo) exit(EXIT_FAILURE);
    nuevo->tipo = NODO_OPERANDO; nuevo->valor = caracter;
    nuevo->izquierdo = nuevo->derecho = NULL;
    return nuevo;
}

Nodo* crear_nodo_binario(char operador, Nodo* izquierdo, Nodo* derecho) {
    Nodo* nuevo = (Nodo*)malloc(sizeof(Nodo));
    if (!nuevo) exit(EXIT_FAILURE);
    nuevo->tipo = (operador == '|') ? NODO_UNION : NODO_CONCAT;
    nuevo->valor = operador; nuevo->izquierdo = izquierdo; nuevo->derecho = derecho;
    return nuevo;
}

Nodo* crear_nodo_kleene(Nodo* nodo_hijo) {
    Nodo* nuevo = (Nodo*)malloc(sizeof(Nodo));
    if (!nuevo) exit(EXIT_FAILURE);
    nuevo->tipo = NODO_KLEENE; nuevo->valor = '*';
    nuevo->izquierdo = nodo_hijo; nuevo->derecho = NULL;
    return nuevo;
}

void imprimir_expresion(Nodo* raiz) {
    if (raiz == NULL) return;
    if (raiz->tipo != NODO_OPERANDO) printf("(");
    imprimir_expresion(raiz->izquierdo);
    printf("%c", raiz->valor);
    imprimir_expresion(raiz->derecho);
    if (raiz->tipo != NODO_OPERANDO) printf(")");
}

// ============================================================================
// PROTOTIPOS DEL PARSER DESCENDENTE RECURSIVO (Modificados para retornar Nodos)
// ============================================================================
Nodo* E();
Nodo* Edash(Nodo* izq_heredado);
Nodo* T();
Nodo* Tdash(Nodo* izq_heredado);
Nodo* F();
Nodo* Fdash(Nodo* izq_heredado);
Nodo* P();

const char *cursor;
char string[64];

// ============================================================================
// FUNCIÓN PRINCIPAL
// ============================================================================
int main(){
    puts("Enter the Regular Expression (Usar letras a, b, c y operadores . | * )");
    scanf("%s", string);
    cursor = string;
    puts("");
    puts("Input            Action");
    puts("--------------------------------");

    // Invocar el axioma inicial E
    Nodo* raiz_arbol = E();

    if (raiz_arbol != NULL && *cursor == '\0'){
        puts("--------------------------------");
        puts("Regular Expression is successfully parsed");
        printf("\nArbol de Expresion Generado de forma exitosa (Infix): ");
        imprimir_expresion(raiz_arbol);
        printf("\n");
        return 0;
    } else {
        puts("--------------------------------");
        puts("Error in parsing Regular Expression");
        return 1;
    }
}

// ============================================================================
// IMPLEMENTACIÓN DE REGLAS DE GRAMÁTICA CON CONSTRUCCIÓN DE NODOS
// ============================================================================

// E -> T E'
Nodo* E(){
   switch (*cursor) {
       case 'a':
       case 'b':
       case 'c':
       case '(':
             printf("%-16s E -> T E'\n", cursor);
             Nodo* nodo_t = T();
             if (nodo_t != NULL) {
                 return Edash(nodo_t); // Le hereda el subárbol de T a E'
             }
             return NULL;
       default:
             return NULL;
   }
}

// E' -> | T E' | $
Nodo* Edash(Nodo* izq_heredado) {
   switch (*cursor) {
       case '|':
             printf("%-16s E' -> | T E'\n", cursor);
             cursor++; // Consumir '|'

             Nodo* nodo_t = T();
             if (nodo_t != NULL) {
                 // Estructura el operador actual como nodo binario uniendo el heredado y el nuevo T
                 Nodo* nodo_union = crear_nodo_binario('|', izq_heredado, nodo_t);
                 return Edash(nodo_union); // Continúa pasándolo hacia la derecha
             }
             return NULL;
       case ')':
       case '\0':
             printf("%-16s E' -> $\n", cursor);
             return izq_heredado; // Caso base (épsilon): Retorna el subárbol acumulado intacto
       default:
             return NULL;
    }
}

// T -> F T'
Nodo* T(){
   switch (*cursor) {
       case 'a':
       case 'b':
       case 'c':
       case '(':
             printf("%-16s T -> F T'\n", cursor);
             Nodo* nodo_f = F();
             if (nodo_f != NULL) {
                 return Tdash(nodo_f); // Le hereda el subárbol de F a T'
             }
             return NULL;
       default:
             return NULL;
   }
}

// T' -> . F T' | $
Nodo* Tdash(Nodo* izq_heredado){
   switch (*cursor) {
       case '.':
             printf("%-16s T' -> . F T'\n", cursor);
             cursor++; // Consumir '.'

             Nodo* nodo_f = F();
             if (nodo_f != NULL) {
                 Nodo* nodo_concat = crear_nodo_binario('.', izq_heredado, nodo_f);
                 return Tdash(nodo_concat);
             }
             return NULL;
       case '|':
       case ')':
       case '\0':
             printf("%-16s T' -> $\n", cursor);
             return izq_heredado; // Caso base (épsilon)
       default:
             return NULL;
    }
}

// F -> P F'
Nodo* F(){
   switch (*cursor) {
       case 'a':
       case 'b':
       case 'c':
       case '(':
             printf("%-16s F -> P F'\n", cursor);
             Nodo* nodo_p = P();
             if (nodo_p != NULL) {
                 return Fdash(nodo_p); // Le hereda el subárbol de P a F'
             }
             return NULL;
       default:
             return NULL;
   }
}

// F' -> * F' | $
Nodo* Fdash(Nodo* izq_heredado){
   switch (*cursor) {
      case '*':
             printf("%-16s F' -> * F' \n", cursor);
             cursor++; // Consumir '*'

             // Aplica la clausura sobre el nodo heredado de la izquierda de forma unaria
             Nodo* nodo_estrella = crear_nodo_kleene(izq_heredado);
             return Fdash(nodo_estrella); // Evalúa si hay más estrellas consecutivas (ej: a**)
      case '|':
      case '.':
      case ')':
      case '\0':
             printf("%-16s F' -> $\n", cursor);
             return izq_heredado; // Caso base (lambda)
      default:
             return NULL;
    }
}

// P -> ( E ) | a | b | c
Nodo* P(){
   switch (*cursor) {
      case '(':
             printf("%-16s P -> ( E )\n", cursor);
             cursor++;

             Nodo* nodo_e = E();
             if (nodo_e != NULL) {
                if (*cursor == ')'){
                   cursor++; // Consumir ')'
                   return nodo_e;
                }
             }
             return NULL;

       case 'a':
       case 'b':
       case 'c':
             printf("%-16s P -> %c\n", cursor, *cursor);
             Nodo* nodo_hoja = crear_nodo_operando(*cursor);
             cursor++; // Avanzar el carácter del alfabeto consumido
             return nodo_hoja;
       default:
             return NULL;
    }
}
