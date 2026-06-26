#include <stdio.h>
#include <string.h>
#include <stdbool.h>

// ============================================================================
// ESTRUCTURAS DEL AFD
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
// FUNCIÓN ITERATIVA DE EVALUACIÓN
// ============================================================================
bool simular_afd_iterativo(AFD afd, const char *cadena) {
    int id_estado_actual = afd.estados[0].id; // Arranca en el estado inicial (AFD_0)
    int longitud = strlen(cadena);

    for (int i = 0; i < longitud; i++) {
        char caracter_actual = cadena[i];
        bool transicion_encontrada = false;

        // Recorremos las transiciones buscando una coincidencia exacta
        for (int j = 0; j < afd.cant_transiciones; j++) {
            if (afd.transiciones[j].origen_id == id_estado_actual &&
                afd.transiciones[j].simbolo == caracter_actual) {

                id_estado_actual = afd.transiciones[j].destino_id; // Salto al siguiente estado
                transicion_encontrada = true;
                break;
            }
        }

        // Si el carácter que ingresaste no tiene transición desde el estado actual...
        if (!transicion_encontrada) {
            return false; // Muere el autómata prematuramente (cadena rechazada)
        }
    }

    // Al terminar de leer la palabra, verificamos si caímos en un estado final
    for (int i = 0; i < afd.cant_estados; i++) {
        if (afd.estados[i].id == id_estado_actual) {
            return afd.estados[i].esFinal == 1;
        }
    }

    return false;
}

// ============================================================================
// MAIN INTERACTIVO
// ============================================================================
int main() {
    printf("=== PUNTO 7: EVALUADOR INTERACTIVO DE CADENAS SOBRE AFD ===\n");
    printf("Este automata reconoce el lenguaje de la ER: a.b*.c\n");
    printf("Escribi 'salir' para terminar el programa.\n");
    printf("-----------------------------------------------------------\n\n");

    // --- CONSTRUCCIÓN MANUAL DEL AFD PARA: a.b*.c ---
    AFD mi_afd;
    mi_afd.cant_estados = 4;       // Usaremos 4 estados (0, 1, 2 y un estado de error)
    mi_afd.cant_transiciones = 4;   // Definimos 4 caminos válidos

    // Definición de Estados
    mi_afd.estados[0].id = 0; mi_afd.estados[0].esFinal = 0; // Estado Inicial (Nada leído)
    mi_afd.estados[1].id = 1; mi_afd.estados[1].esFinal = 0; // Ya leyó la 'a' (Puede recibir 'b's o ir a la 'c')
    mi_afd.estados[2].id = 2; mi_afd.estados[2].esFinal = 1; // ¡ESTADO FINAL DE ACEPTACIÓN! (Ya leyó la 'c')

    // Definición de la lógica de Caminos (Transiciones)
    // 1. Desde el inicio (0), con una 'a' vas al estado (1)
    mi_afd.transiciones[0].origen_id = 0; mi_afd.transiciones[0].simbolo = 'a'; mi_afd.transiciones[0].destino_id = 1;

    // 2. Si estás en (1) y viene una 'b', te quedás haciendo bucle en el estado (1) para simular el b*
    mi_afd.transiciones[1].origen_id = 1; mi_afd.transiciones[1].simbolo = 'b'; mi_afd.transiciones[1].destino_id = 1;

    // 3. Si estás en (1) y viene la 'c' de cierre, avanzás al estado final (2)
    mi_afd.transiciones[2].origen_id = 1; mi_afd.transiciones[2].simbolo = 'c'; mi_afd.transiciones[2].destino_id = 2;

    // --- BUCLE DE INTERACCIÓN ---
    char cadena_usuario[100];

    while (1) {
        printf("Ingresa una cadena para evaluar: ");
        scanf("%s", cadena_usuario);

        if (strcmp(cadena_usuario, "salir") == 0) {
            printf("\nPrograma finalizado.\n");
            break;
        }

        if (simular_afd_iterativo(mi_afd, cadena_usuario)) {
            printf(">> Resultado: [ACEPTADA] Cumple con la estructura de 'a.b*.c'\n\n");
        } else {
            printf(">> Resultado: [RECHAZADA]\n\n");
        }
    }

    return 0;
}
