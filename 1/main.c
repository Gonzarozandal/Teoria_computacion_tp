#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

// definimnos tipo de nodo. 'E' (lambda), unión '|', concatenación '.', Kleene '*'
typedef enum {
    NODO_OPERANDO,
    NODO_UNION,
    NODO_CONCAT,
    NODO_KLEENE
} TipoNodo;

// Estructura del nodo del árbol binario
typedef struct Nodo {
    TipoNodo tipo;
    char valor;
    struct Nodo *izquierdo;
    struct Nodo *derecho;
} Nodo;

// --- Funciones para la Creación de Nodos ---

// Crea un nodo hoja (operando del alfabeto o 'E' para lambda)

Nodo* crear_nodo_operando(char caracter) {
    Nodo* nuevo_nodo = (Nodo*)malloc(sizeof(Nodo));
    if (!nuevo_nodo) {
        perror("Error de asignación de memoria");
        exit(EXIT_FAILURE);
    }
    nuevo_nodo->tipo = NODO_OPERANDO;
    nuevo_nodo->valor = caracter;
    nuevo_nodo->izquierdo = NULL;
    nuevo_nodo->derecho = NULL;
    return nuevo_nodo;
}

// Crea un nodo para un operador binario (Unión '|' o Concatenación '.')
Nodo* crear_nodo_operador_binario(char operador, Nodo* izquierdo, Nodo* derecho) {
    Nodo* nuevo_nodo = (Nodo*)malloc(sizeof(Nodo));
    if (!nuevo_nodo) {
        perror("Error de asignación de memoria");
        exit(EXIT_FAILURE);
    }
    nuevo_nodo->tipo = (operador == '|') ? NODO_UNION : NODO_CONCAT;
    nuevo_nodo->valor = operador;
    nuevo_nodo->izquierdo = izquierdo;
    nuevo_nodo->derecho = derecho;
    return nuevo_nodo;
}

// Crea un nodo para la clausura de Kleene (*)
Nodo* crear_nodo_kleene(Nodo* nodo_hijo) {
    Nodo* nuevo_nodo = (Nodo*)malloc(sizeof(Nodo));
    if (!nuevo_nodo) {
        perror("Error de asignación de memoria");
        exit(EXIT_FAILURE);
    }
    nuevo_nodo->tipo = NODO_KLEENE;
    nuevo_nodo->valor = '*';
    nuevo_nodo->izquierdo = nodo_hijo;  // Por convención, el subárbol va a la izquierda
    nuevo_nodo->derecho = NULL;        // No tiene hijo derecho al ser un operador unario
    return nuevo_nodo;
}

// --- Funciones Auxiliares ---

// Imprime la expresión regular recorriendo el árbol
void imprimir_expresion(Nodo* raiz) {
    if (raiz == NULL) return;
    if (raiz->tipo != NODO_OPERANDO) printf("(");

    imprimir_expresion(raiz->izquierdo);
    printf("%c", raiz->valor);
    imprimir_expresion(raiz->derecho);
    if (raiz->tipo != NODO_OPERANDO) printf(")");
}

// Libera recursivamente la memoria para evitar fugas
void liberar_arbol(Nodo* raiz) {
    if (raiz == NULL) return;
    liberar_arbol(raiz->izquierdo);
    liberar_arbol(raiz->derecho);
    free(raiz);
}

// --- Función Principal ---
int main() {
    printf("Construyendo el arbol para la expresion regular: (a.b)|c*\n\n");


    Nodo* nodo_a = crear_nodo_operando('a');
    Nodo* nodo_b = crear_nodo_operando('b');
    Nodo* concat_ab = crear_nodo_operador_binario('.', nodo_a, nodo_b);

    Nodo* nodo_c = crear_nodo_operando('c');
    Nodo* kleene_c = crear_nodo_kleene(nodo_c);

    Nodo* raiz = crear_nodo_operador_binario('|', concat_ab, kleene_c);

    printf("Expresion regular resultante: ");
    imprimir_expresion(raiz);
    printf("\n");

    liberar_arbol(raiz);

    return 0;
}
