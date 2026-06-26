#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

// ============================================================================
// 1. ESTRUCTURAS DEL AFN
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

// ============================================================================
// 2. ESTRUCTURAS DEL AFD
// ============================================================================
typedef struct {
    int ids_afn[100];
    int tam;
} ConjuntoEstados;

typedef struct {
    int id;
    int esFinal;
    ConjuntoEstados subconjunto;
} EstadoAFD;

typedef struct {
    int origen_id;
    char simbolo;
    int destino_id;
} TransicionAFD;

typedef struct {
    EstadoAFD estados[50];
    int cant_estados;
    TransicionAFD transiciones[200];
    int cant_transiciones;
} AFD;

// ============================================================================
// 3. FUNCIONES DE CONSTRUCCIÓN DEL AFN (¡Acá está agregarTransicion!)
// ============================================================================
Estado* crearEstadoSimple(int *id_global, int esFinal) {
    Estado *e = (Estado *) malloc(sizeof(Estado));
    if (!e) exit(EXIT_FAILURE);
    e->id = (*id_global)++;
    e->esFinal = esFinal;
    e->transiciones = NULL;
    e->visitado = 0;
    return e;
}

void agregarTransicion(Estado *origen, char simbolo, Estado *destino) {
    Transicion *t = (Transicion *) malloc(sizeof(Transicion));
    if (!t) exit(EXIT_FAILURE);
    t->simbolo = simbolo;
    t->destino = destino;
    t->siguiente = origen->transiciones;
    origen->transiciones = t;
}

// ============================================================================
// 4. FUNCIONES AUXILIARES DE CONJUNTOS
// ============================================================================
void agregar_a_conjunto(ConjuntoEstados *c, int id) {
    for (int i = 0; i < c->tam; i++) {
        if (c->ids_afn[i] == id) return;
    }
    c->ids_afn[c->tam++] = id;
}

bool conjuntos_iguales(ConjuntoEstados *c1, ConjuntoEstados *c2) {
    if (c1->tam != c2->tam) return false;
    for (int i = 0; i < c1->tam; i++) {
        bool encontrado = false;
        for (int j = 0; j < c2->tam; j++) {
            if (c1->ids_afn[i] == c2->ids_afn[j]) {
                encontrado = true;
                break;
            }
        }
        if (!encontrado) return false;
    }
    return true;
}

// ============================================================================
// 5. ALGORITMO DE SUBCONJUNTOS (AFN TO AFD)
// ============================================================================
void e_clausura_recursiva(Estado *actual, ConjuntoEstados *resultado) {
    if (actual == NULL) return;
    agregar_a_conjunto(resultado, actual->id);

    for (Transicion *t = actual->transiciones; t != NULL; t = t->siguiente) {
        if (t->simbolo == 'E') {
            int tam_antes = resultado->tam;
            agregar_a_conjunto(resultado, t->destino->id);
            if (resultado->tam > tam_antes) {
                e_clausura_recursiva(t->destino, resultado);
            }
        }
    }
}

Estado* buscar_por_id(Estado* actual, int id) {
    if (actual == NULL) return NULL;
    if (actual->id == id) return actual;
    if (actual->visitado) return NULL;
    actual->visitado = 1;

    for (Transicion *t = actual->transiciones; t != NULL; t = t->siguiente) {
        Estado* encontrado = buscar_por_id(t->destino, id);
        if (encontrado != NULL) return encontrado;
    }
    return NULL;
}

void resetear_visitas(Estado* e) {
    if (e == NULL || !e->visitado) return;
    e->visitado = 0;
    for (Transicion *t = e->transiciones; t != NULL; t = t->siguiente) resetear_visitas(t->destino);
}

ConjuntoEstados calcular_e_clausura(ConjuntoEstados entrada, Estado *raiz_afn) {
    ConjuntoEstados resultado;
    resultado.tam = 0;

    for (int i = 0; i < entrada.tam; i++) {
        Estado* est = buscar_por_id(raiz_afn, entrada.ids_afn[i]);
        resetear_visitas(raiz_afn);
        if (est != NULL) {
            e_clausura_recursiva(est, &resultado);
        }
    }
    return resultado;
}

// Función Mover
ConjuntoEstados mover(ConjuntoEstados entrada, char simbolo, Estado *raiz_afn) {
    ConjuntoEstados resultado;
    resultado.tam = 0;

    for (int i = 0; i < entrada.tam; i++) {
        Estado* est = buscar_por_id(raiz_afn, entrada.ids_afn[i]);
        resetear_visitas(raiz_afn);
        if (est != NULL) {
            for (Transicion *t = est->transiciones; t != NULL; t = t->siguiente) {
                if (t->simbolo == simbolo) {
                    agregar_a_conjunto(&resultado, t->destino->id);
                }
            }
        }
    }
    return resultado;
}

// Convertidor Principal
AFD convertir_afn_a_afd(AFN afn, char* alfabeto, int tam_alfabeto) {
    AFD afd;
    afd.cant_estados = 0;
    afd.cant_transiciones = 0;

    // 1. Estado inicial del AFD
    ConjuntoEstados inicial_afn;
    inicial_afn.tam = 0;
    agregar_a_conjunto(&inicial_afn, afn.inicial->id);

    ConjuntoEstados base = calcular_e_clausura(inicial_afn, afn.inicial);

    EstadoAFD nuevo_inicial;
    nuevo_inicial.id = afd.cant_estados++;
    nuevo_inicial.subconjunto = base;
    nuevo_inicial.esFinal = 0;

    for (int i = 0; i < base.tam; i++) {
        if (base.ids_afn[i] == afn.final->id) nuevo_inicial.esFinal = 1;
    }
    afd.estados[0] = nuevo_inicial;

    // 2. Bucle de procesamiento de subconjuntos
    int marcados = 0;
    while (marcados < afd.cant_estados) {
        EstadoAFD actual_afd = afd.estados[marcados++];

        for (int a = 0; a < tam_alfabeto; a++) {
            char simbolo = alfabeto[a];

            ConjuntoEstados conjunto_movido = mover(actual_afd.subconjunto, simbolo, afn.inicial);
            ConjuntoEstados conjunto_clausura = calcular_e_clausura(conjunto_movido, afn.inicial);

            if (conjunto_clausura.tam == 0) continue;

            int id_destino = -1;
            for (int i = 0; i < afd.cant_estados; i++) {
                if (conjuntos_iguales(&afd.estados[i].subconjunto, &conjunto_clausura)) {
                    id_destino = afd.estados[i].id;
                    break;
                }
            }

            if (id_destino == -1) {
                EstadoAFD nuevo_estado;
                nuevo_estado.id = afd.cant_estados;
                nuevo_estado.subconjunto = conjunto_clausura;
                nuevo_estado.esFinal = 0;
                for (int i = 0; i < conjunto_clausura.tam; i++) {
                    if (conjunto_clausura.ids_afn[i] == afn.final->id) nuevo_estado.esFinal = 1;
                }
                afd.estados[afd.cant_estados] = nuevo_estado;
                id_destino = nuevo_estado.id;
                afd.cant_estados++;
            }

            TransicionAFD t;
            t.origen_id = actual_afd.id;
            t.simbolo = simbolo;
            t.destino_id = id_destino;
            afd.transiciones[afd.cant_transiciones++] = t;
        }
    }
    return afd;
}

// ============================================================================
// 6. EXPORTAR EL AFD A DOT
// ============================================================================
void exportar_afd_dot(AFD afd, const char *nombre_archivo) {
    FILE *f = fopen(nombre_archivo, "w");
    if (!f) return;

    fprintf(f, "digraph AFD {\n    rankdir=LR;\n    node [style=filled, fillcolor=white];\n");
    fprintf(f, "    inicio [shape=point];\n    inicio -> N%d;\n", afd.estados[0].id);

    for (int i = 0; i < afd.cant_estados; i++) {
        if (afd.estados[i].esFinal) {
            fprintf(f, "    N%d [shape=doublecircle, label=\"AFD_%d\"];\n", afd.estados[i].id, afd.estados[i].id);
        } else {
            fprintf(f, "    N%d [shape=circle, label=\"AFD_%d\"];\n", afd.estados[i].id, afd.estados[i].id);
        }
    }

    for (int i = 0; i < afd.cant_transiciones; i++) {
        fprintf(f, "    N%d -> N%d [label=\"%c\"];\n", afd.transiciones[i].origen_id, afd.transiciones[i].destino_id, afd.transiciones[i].simbolo);
    }

    fprintf(f, "}\n");
    fclose(f);
    printf("[OK] Archivo AFD '%s' generado exitosamente.\n", nombre_archivo);
}

// ============================================================================
// 7. FUNCIÓN PRINCIPAL (MAIN) CORRECTAMENTE UBICADA AL FINAL
// ============================================================================
int main() {
    printf("=== Ejecutando Punto 5: AFN a AFD (Construccion de Subconjuntos) ===\n\n");
    int id_g = 0;

    AFN afn_ejemplo;
    afn_ejemplo.inicial = crearEstadoSimple(&id_g, 0);
    afn_ejemplo.final = crearEstadoSimple(&id_g, 1);

    Estado* camino_a = crearEstadoSimple(&id_g, 0);
    Estado* camino_b = crearEstadoSimple(&id_g, 0);

    // Conexiones del AFN (Llamadas corregidas con 'c' en español)
    agregarTransicion(afn_ejemplo.inicial, 'E', camino_a);
    agregarTransicion(afn_ejemplo.inicial, 'E', camino_b);

    Estado* fin_a = crearEstadoSimple(&id_g, 0);
    agregarTransicion(camino_a, 'a', fin_a);

    Estado* fin_b = crearEstadoSimple(&id_g, 0);
    agregarTransicion(camino_b, 'b', fin_b);

    agregarTransicion(fin_a, 'E', afn_ejemplo.final);
    agregarTransicion(fin_b, 'E', afn_ejemplo.final);

    char alfabeto[] = {'a', 'b'};
    int tam_alfabeto = 2;

    // Ejecutar algoritmo de subconjuntos
    AFD resultado_afd = convertir_afn_a_afd(afn_ejemplo, alfabeto, tam_alfabeto);

    // Exportar gráfico
    exportar_afd_dot(resultado_afd, "salida_punto5_afd.dot");

    return 0;
}
