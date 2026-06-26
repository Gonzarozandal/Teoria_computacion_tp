#include <stdio.h>
#include <stdlib.h>

// Reutilizamos la estructura definida previamente
typedef enum {
    NODO_OPERANDO,
    NODO_UNION,
    NODO_CONCAT,
    NODO_KLEENE
} TipoNodo;

typedef struct Nodo {
    TipoNodo tipo;
    char valor;
    struct Nodo *izquierdo;
    struct Nodo *derecho;
} Nodo;

// --- Función Auxiliar Recursiva para exportar subárboles ---
void exportar_dot_recursivo(Nodo* raiz, FILE* archivo) {
    if (raiz == NULL) return;

    // 1. Definir el nodo actual con su etiqueta.
    // 'N%p' sirve para garantizar un ID único basado en la dirección de memoria.
    fprintf(archivo, "    N%p[label=\"%c\"];\n", (void*)raiz, raiz->valor);


    if (raiz->izquierdo != NULL) {
        fprintf(archivo, "    N%p -> N%p;\n", (void*)raiz, (void*)raiz->izquierdo);
        exportar_dot_recursivo(raiz->izquierdo, archivo);
    }


    if (raiz->derecho != NULL) {
        fprintf(archivo, "    N%p -> N%p;\n", (void*)raiz, (void*)raiz->derecho);
        exportar_dot_recursivo(raiz->derecho, archivo);
    }
}

// --- Función Principal de Exportación  ---
void exportar_arbol_a_dot(Nodo* raiz, const char* nombre_archivo) {
    FILE* archivo = fopen(nombre_archivo, "w");
    if (archivo == NULL) {
        perror("Error al abrir o crear el archivo DOT");
        return;
    }

    fprintf(archivo, "digraph G {\n");

    // Recorrido recursivo para escribir los nodos y aristas
    exportar_dot_recursivo(raiz, archivo);

    fprintf(archivo, "}\n");

    fclose(archivo);
    printf("El archivo '%s' se ha generado exitosamente en formato DOT.\n", nombre_archivo);
}
// Funciones de creación rápida
Nodo* crear_nodo_operando(char c) {
    Nodo* n = (Nodo*)malloc(sizeof(Nodo));
    n->tipo = NODO_OPERANDO;
    n->valor = c;
    n->izquierdo = n->derecho = NULL;
    return n;
}

Nodo* crear_nodo_binario(char op, Nodo* i, Nodo* d) {
    Nodo* n = (Nodo*)malloc(sizeof(Nodo));
    n->tipo = (op == '|') ? NODO_UNION : NODO_CONCAT;
    n->valor = op; n->izquierdo = i;
    n->derecho = d;
    return n;
}

Nodo* crear_nodo_kleene(Nodo* hijo) {
    Nodo* n = (Nodo*)malloc(sizeof(Nodo));
    n->tipo = NODO_KLEENE; n->valor = '*';
    n->izquierdo = hijo;
    n->derecho = NULL;
    return n;
}

int main() {
    printf("Construyendo el arbol para la expresion: a.(b|c)*.c\n\n");


    Nodo* nodo_b = crear_nodo_operando('b');
    Nodo* nodo_c = crear_nodo_operando('c');
    Nodo* union_bc = crear_nodo_binario('|', nodo_b, nodo_c);

    Nodo* kleene_bc = crear_nodo_kleene(union_bc);

    Nodo* nodo_a = crear_nodo_operando('a');
    Nodo* concat_izquierda = crear_nodo_binario('.', nodo_a, kleene_bc);

    Nodo* nodo_c2 = crear_nodo_operando('c');

    Nodo* raiz = crear_nodo_binario('.', concat_izquierda, nodo_c2);

    // Llamada a la función para generar el archivo .dot
    exportar_arbol_a_dot(raiz, "expresion_regular.dot");

    return 0;
}
