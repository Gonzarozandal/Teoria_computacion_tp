#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ============================================================================
// 1. ESTRUCTURAS DEL ÁRBOL DE EXPRESIÓN BINARIO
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
    nuevo->tipo = NODO_OPERANDO; nuevo->valor = caracter;
    nuevo->izquierdo = nuevo->derecho = NULL;
    return nuevo;
}

Nodo* crear_nodo_binario(char operador, Nodo* izquierdo, Nodo* derecho) {
    Nodo* nuevo = (Nodo*)malloc(sizeof(Nodo));
    nuevo->tipo = (operador == '|') ? NODO_UNION : NODO_CONCAT;
    nuevo->valor = operador; nuevo->izquierdo = izquierdo; nuevo->derecho = derecho;
    return nuevo;
}

Nodo* crear_nodo_kleene(Nodo* nodo_hijo) {
    Nodo* nuevo = (Nodo*)malloc(sizeof(Nodo));
    nuevo->tipo = NODO_KLEENE; nuevo->valor = '*';
    nuevo->izquierdo = nodo_hijo; nuevo->derecho = NULL;
    return nuevo;
}

// ============================================================================
// 2. ESTRUCTURAS Y OPERACIONES DEL AFN
// ============================================================================
typedef struct Estado Estado;
typedef struct Transicion Transicion;

struct Transicion {
    char simbolo;
    Estado *destino;
    Transicion *siguiente;
};

struct Estado {
    int id;
    int esFinal;
    Transicion *transiciones;
    int visitado;
};

typedef struct {
    Estado *inicial;
    Estado *final;
} AFN;

int contador_estados_id = 0;

Estado* crearEstado(int esFinal) {
    Estado *e = (Estado *) malloc(sizeof(Estado));
    e->id = contador_estados_id++; e->esFinal = esFinal;
    e->transiciones = NULL; e->visitado = 0;
    return e;
}

void agregarTransicion(Estado *origen, char simbolo, Estado *destino) {
    Transicion *t = (Transicion *) malloc(sizeof(Transicion));
    t->simbolo = simbolo; t->destino = destino;
    t->siguiente = origen->transiciones; origen->transiciones = t;
}

// --- Operaciones de Thompson ---
AFN construir_afn_basico(char simbolo) {
    AFN afn;
    afn.inicial = crearEstado(0);
    afn.final = crearEstado(1);
    agregarTransicion(afn.inicial, simbolo, afn.final);
    return afn;
}

AFN union_afn(AFN A, AFN B) {
    AFN resultado = { crearEstado(0), crearEstado(1) };
    A.final->esFinal = 0; B.final->esFinal = 0;

    agregarTransicion(resultado.inicial, 'E', A.inicial);
    agregarTransicion(resultado.inicial, 'E', B.inicial);
    agregarTransicion(A.final, 'E', resultado.final);
    agregarTransicion(B.final, 'E', resultado.final);
    return resultado;
}

AFN concatenacion_afn(AFN A, AFN B) {
    AFN resultado;
    resultado.inicial = A.inicial;
    A.final->esFinal = 0;
    agregarTransicion(A.final, 'E', B.inicial);
    resultado.final = B.final;
    resultado.final->esFinal = 1;
    return resultado;
}

AFN clausura_kleene_afn(AFN A) {
    AFN resultado = { crearEstado(0), crearEstado(1) };
    A.final->esFinal = 0;

    agregarTransicion(resultado.inicial, 'E', A.inicial);
    agregarTransicion(resultado.inicial, 'E', resultado.final);
    agregarTransicion(A.final, 'E', A.inicial);
    agregarTransicion(A.final, 'E', resultado.final);
    return resultado;
}

// ============================================================================
// 3. FUNCIÓN PRINCIPAL EXIGIDA: ER_A_AFN (ALGORITMO DE THOMPSON)
// ============================================================================
AFN convertir_er_a_afn(Nodo* raiz_arbol) {
    if (raiz_arbol == NULL) {
        // Retorno de seguridad por si el árbol está vacío
        AFN vacio = { NULL, NULL };
        return vacio;
    }

    // Caso base: Es una hoja (operando como 'a', 'b', o 'E' para lambda)
    if (raiz_arbol->tipo == NODO_OPERANDO) {
        return construir_afn_basico(raiz_arbol->valor);
    }

    // Casos recursivos: Procesar subárboles primero (Postorden)
    AFN afn_izq = convertir_er_a_afn(raiz_arbol->izquierdo);
    AFN afn_der = convertir_er_a_afn(raiz_arbol->derecho);

    // Aplicar la operación de Thompson según el tipo de nodo raíz actual
    switch (raiz_arbol->tipo) {
        case NODO_CONCAT:
            return concatenacion_afn(afn_izq, afn_der);
        case NODO_UNION:
            return union_afn(afn_izq, afn_der);
        case NODO_KLEENE:
            return clausura_kleene_afn(afn_izq);
        default:
            printf("Error: Tipo de nodo no reconocido.\n");
            exit(EXIT_FAILURE);
    }
}

// ============================================================================
// 4. FUNCIONES DE EXPORTACIÓN Y CONTROL DOT
// ============================================================================
void escribir_transiciones_dot(Estado *e, FILE *f) {
    if (e == NULL || e->visitado) return;
    e->visitado = 1;
    if (e->esFinal) fprintf(f, "    N%d [shape=doublecircle];\n", e->id);
    else fprintf(f, "    N%d [shape=circle];\n", e->id);

    for (Transicion *t = e->transiciones; t != NULL; t = t->siguiente) {
        fprintf(f, "    N%d -> N%d [label=\"%c\"];\n", e->id, t->destino->id, t->simbolo);
        escribir_transiciones_dot(t->destino, f);
    }
}

void limpiar_visitas(Estado *e) {
    if (e == NULL || !e->visitado) return;
    e->visitado = 0;
    for (Transicion *t = e->transiciones; t != NULL; t = t->siguiente) limpiar_visitas(t->destino);
}

void exportar_afn_dot(AFN afn, const char *nombre_archivo) {
    FILE *f = fopen(nombre_archivo, "w");
    if (!f) return;
    fprintf(f, "digraph AFN {\n    rankdir=LR;\n    node [style=filled, fillcolor=white];\n");
    fprintf(f, "    inicio [shape=point];\n    inicio -> N%d;\n", afn.inicial->id);
    escribir_transiciones_dot(afn.inicial, f);
    fprintf(f, "}\n");
    fclose(f);
    limpiar_visitas(afn.inicial);
    printf("[OK] Archivo '%s' creado con éxito.\n", nombre_archivo);
}

// ============================================================================
// 5. PRUEBA DEL SISTEMA COMPLETO (MAIN)
// ============================================================================
int main() {
    printf("--- Traduciendo Arbol de ER a AFN (Thompson) ---\n\n");
    contador_estados_id = 0;


    Nodo* a = crear_nodo_operando('a');
    Nodo* b = crear_nodo_operando('b');
    Nodo* op_union = crear_nodo_binario('|', a, b);
    Nodo* raiz_arbol = crear_nodo_kleene(op_union);

    AFN afn_final = convertir_er_a_afn(raiz_arbol);

    exportar_afn_dot(afn_final, "afn_thompson_automatico.dot");

    return 0;
}
