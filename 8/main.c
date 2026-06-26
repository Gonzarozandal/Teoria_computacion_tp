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
// SIMULADOR ITERATIVO DEL AFD (
// ============================================================================
bool simular_afd_iterativo(AFD afd, const char *cadena) {
    int id_estado_actual = afd.estados[0].id;
    int longitud = strlen(cadena);

    for (int i = 0; i < longitud; i++) {
        char caracter_actual = cadena[i];
        bool transicion_encontrada = false;

        for (int j = 0; j < afd.cant_transiciones; j++) {
            if (afd.transiciones[j].origen_id == id_estado_actual &&
                afd.transiciones[j].simbolo == caracter_actual) {

                id_estado_actual = afd.transiciones[j].destino_id;
                transicion_encontrada = true;
                break;
            }
        }
        if (!transicion_encontrada) return false;
    }

    for (int i = 0; i < afd.cant_estados; i++) {
        if (afd.estados[i].id == id_estado_actual) {
            return afd.estados[i].esFinal == 1;
        }
    }
    return false;
}

// ============================================================================
// FUNCIÓN SOLICITADA: MINIGREP
// ============================================================================
bool minigrep(AFD afd, const char *linea) {
    int longitud_linea = strlen(linea);
    char subcadena[100];

    // Recorremos la línea usando dos índices (i: inicio, j: fin)
    // para extraer absolutamente todas las subcadenas posibles.
    for (int i = 0; i < longitud_linea; i++) {
        for (int j = i + 1; j <= longitud_linea; j++) {

            // Calculamos el tamaño de la subcadena actual
            int tam_subcadena = j - i;

            // Copiamos el fragmento de la línea en nuestra variable auxiliar
            strncpy(subcadena, &linea[i], tam_subcadena);
            subcadena[tam_subcadena] = '\0'; // Clausura de cadena en C

            // Evaluamos la porción extraída en el AFD directo
            if (simular_afd_iterativo(afd, subcadena)) {
                // ¡Coincidencia encontrada! No hace falta seguir buscando
                return true;
            }
        }
    }
    return false; // Se recorrió toda la línea y ningún fragmento coincidió
}

// ============================================================================
// MAIN INTERACTIVO
// ============================================================================
int main() {
    printf("=== PUNTO 8: IMPLEMENTACION INTERACTIVA DE MINIGREP ===\n");
    printf("Buscando el patron de la ER (a.b) adentro de lineas de texto.\n");
    printf("Escribi 'salir' para finalizar.\n");
    printf("-------------------------------------------------------\n\n");

    // --- CONFIGURACIÓN DEL AFD PARA LA ER: a.b ---
    AFD afd_patron;
    afd_patron.cant_estados = 3;
    afd_patron.cant_transiciones = 2;

    afd_patron.estados[0].id = 0; afd_patron.estados[0].esFinal = 0; // Inicio
    afd_patron.estados[1].id = 1; afd_patron.estados[1].esFinal = 0; // Leyó 'a'
    afd_patron.estados[2].id = 2; afd_patron.estados[2].esFinal = 1; // Leyó 'b' (Aceptación)

    afd_patron.transiciones[0].origen_id = 0; afd_patron.transiciones[0].simbolo = 'a'; afd_patron.transiciones[0].destino_id = 1;
    afd_patron.transiciones[1].origen_id = 1; afd_patron.transiciones[1].simbolo = 'b'; afd_patron.transiciones[1].destino_id = 2;

    // --- BUCLE INTERACTIVO ---
    char linea_usuario[256];

    while (1) {
        printf("Ingresa una linea de texto: ");

        // Usamos fgets en vez de scanf para permitir frases con espacios cómodamente
        if (fgets(linea_usuario, sizeof(linea_usuario), stdin) == NULL) break;

        // Remover el salto de línea
        linea_usuario[strcspn(linea_usuario, "\n")] = '\0';

        if (strcmp(linea_usuario, "salir") == 0) {
            printf("\nMinigrep cerrado de forma limpia.\n");
            break;
        }

        // Ejecutar el minigrep sobre la frase tipeada
        if (minigrep(afd_patron, linea_usuario)) {
            printf(">> Resultado: [VERDADERO] (Hay coincidencia en la linea)\n\n");
        } else {
            printf(">> Resultado: [FALSO] (El patron no existe en el texto)\n\n");
        }
    }

    return 0;
}
