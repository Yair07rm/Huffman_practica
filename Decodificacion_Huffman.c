#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>

#define RUTA_CODIFICADO   "Codificacion/codificacion.dat"
#define CARPETA_DECODIF   "Decodificacion"

#pragma pack(push, 1)
typedef struct {
    uint8_t byte;
    uint64_t frecuencia;
} EntradaFrecuencia;
#pragma pack(pop)

typedef struct Nodo {
    uint64_t frecuencia;
    uint8_t caracter;
    struct Nodo *hi0;
    struct Nodo *hd1;
} Nodo;

typedef struct Arbol {
    Nodo *raiz;
    int cantidadNodos;
} Arbol;

Arbol *Inicializar_Arbol(void) {
    Arbol *a = (Arbol *)malloc(sizeof(Arbol));
    if (!a) return NULL;

    a->cantidadNodos = 0;
    a->raiz = NULL;
    return a;
}

Nodo *Crear_Nodo(uint8_t byte, uint64_t frecuencia, Nodo *hi0, Nodo *hd1) {
    Nodo *nuevo = (Nodo *)malloc(sizeof(Nodo));
    if (!nuevo) return NULL;

    nuevo->hi0 = hi0;
    nuevo->hd1 = hd1;
    nuevo->frecuencia = frecuencia;
    nuevo->caracter = byte;
    return nuevo;
}

void Liberar_Nodos(Nodo *raiz) {
    if (!raiz) return;
    Liberar_Nodos(raiz->hi0);
    Liberar_Nodos(raiz->hd1);
    free(raiz);
}

void Liberar_Arbol(Arbol *arbol) {
    if (!arbol) return;
    Liberar_Nodos(arbol->raiz);
    free(arbol);
}

void ordenamiento(Nodo *lista[], int cantidad) {
    for (int i = 1; i < cantidad; i++) {
        Nodo *actual = lista[i];
        int j = i - 1;

        while (j >= 0 && lista[j]->frecuencia > actual->frecuencia) {
            lista[j + 1] = lista[j];
            j--;
        }
        lista[j + 1] = actual;
    }
}

Nodo *Reconstruir_Arbol(Arbol *arbol, const uint64_t ascii[256]) {
    Nodo *listaArboles[256];
    int cantidad = 0;

    for (int x = 0; x < 256; x++) {
        if (ascii[x] > 0) {
            Nodo *hoja = Crear_Nodo((uint8_t)x, ascii[x], NULL, NULL);
            if (!hoja) {
                for (int i = 0; i < cantidad; i++) Liberar_Nodos(listaArboles[i]);
                return NULL;
            }
            listaArboles[cantidad++] = hoja;
            arbol->cantidadNodos++;
        }
    }

    while (cantidad > 1) {
        ordenamiento(listaArboles, cantidad);

        uint64_t suma = listaArboles[0]->frecuencia + listaArboles[1]->frecuencia;
        Nodo *padre = Crear_Nodo(0, suma, listaArboles[0], listaArboles[1]);
        if (!padre) {
            for (int i = 0; i < cantidad; i++) Liberar_Nodos(listaArboles[i]);
            return NULL;
        }

        for (int i = 0; i < cantidad - 2; i++) {
            listaArboles[i] = listaArboles[i + 2];
        }

        cantidad--;
        listaArboles[cantidad - 1] = padre;
        arbol->cantidadNodos++;
    }

    if (cantidad == 1) {
        arbol->raiz = listaArboles[0];
    }

    return arbol->raiz;
}

int main(void) {
    clock_t inicio = clock();

    char nombre_salida[512];
    char ruta_salida[1024];
    uint64_t ascii[256] = {0};

    printf("Ingresa el nombre del archivo decodificado con extension (ej. recuperado.txt): ");
    if (!fgets(nombre_salida, sizeof(nombre_salida), stdin)) {
        return 1;
    }
    nombre_salida[strcspn(nombre_salida, "\r\n")] = '\0';

    if (nombre_salida[0] == '\0') {
        fprintf(stderr, "Error: debes especificar un nombre de archivo de salida.\n");
        return 1;
    }

    snprintf(ruta_salida, sizeof(ruta_salida), "%s/%s", CARPETA_DECODIF, nombre_salida);

    FILE *fp = fopen(RUTA_CODIFICADO, "rb");
    if (!fp) {
        perror("Error al abrir Codificacion/codificacion.dat");
        return 1;
    }

    uint16_t total_simbolos = 0;
    uint64_t longitud_original = 0;

    if (fread(&total_simbolos, sizeof(uint16_t), 1, fp) != 1 ||
        fread(&longitud_original, sizeof(uint64_t), 1, fp) != 1) {
        fprintf(stderr, "Error: encabezado invalido en codificacion.dat\n");
        fclose(fp);
        return 1;
    }

    if (total_simbolos > 256) {
        fprintf(stderr, "Error: cantidad de simbolos corrupta (%u)\n", total_simbolos);
        fclose(fp);
        return 1;
    }

    for (uint16_t i = 0; i < total_simbolos; i++) {
        EntradaFrecuencia entrada;
        if (fread(&entrada, sizeof(EntradaFrecuencia), 1, fp) != 1) {
            fprintf(stderr, "Error al leer la tabla de frecuencias binaria\n");
            fclose(fp);
            return 1;
        }
        ascii[entrada.byte] = entrada.frecuencia;
    }

    size_t tam_buffer = (longitud_original > 0) ? (size_t)longitud_original : 1;
    unsigned char *salida = (unsigned char *)malloc(tam_buffer);
    if (!salida) {
        perror("Error de memoria para el buffer de salida");
        fclose(fp);
        return 1;
    }

    Arbol *arbol = Inicializar_Arbol();
    if (!arbol) {
        perror("Error de memoria al inicializar el arbol");
        free(salida);
        fclose(fp);
        return 1;
    }

    uint64_t bytes_decodificados = 0;

    if (longitud_original > 0) {
        if (!Reconstruir_Arbol(arbol, ascii)) {
            fprintf(stderr, "Error al reconstruir el arbol de Huffman\n");
            Liberar_Arbol(arbol);
            free(salida);
            fclose(fp);
            return 1;
        }

        if (arbol->raiz->hi0 == NULL && arbol->raiz->hd1 == NULL) {
            memset(salida, arbol->raiz->caracter, (size_t)longitud_original);
            bytes_decodificados = longitud_original;
        } else {
            Nodo *actual = arbol->raiz;
            uint8_t byte_leido;

            while (bytes_decodificados < longitud_original &&
                   fread(&byte_leido, sizeof(uint8_t), 1, fp) == 1) {
                for (int bit = 7; bit >= 0 && bytes_decodificados < longitud_original; bit--) {
                    int bit_actual = (byte_leido >> bit) & 1;
                    actual = (bit_actual == 0) ? actual->hi0 : actual->hd1;

                    if (!actual) {
                        fprintf(stderr, "Error: secuencia de bits invalida durante la decodificacion\n");
                        Liberar_Arbol(arbol);
                        free(salida);
                        fclose(fp);
                        return 1;
                    }

                    if (actual->hi0 == NULL && actual->hd1 == NULL) {
                        salida[bytes_decodificados++] = actual->caracter;
                        actual = arbol->raiz;
                    }
                }
            }
        }
    }

    fclose(fp);

    if (bytes_decodificados != longitud_original) {
        fprintf(stderr, "Error: archivo incompleto (%llu de %llu bytes recuperados)\n",
                (unsigned long long)bytes_decodificados,
                (unsigned long long)longitud_original);
        Liberar_Arbol(arbol);
        free(salida);
        return 1;
    }

    FILE *fout = fopen(ruta_salida, "wb");
    if (!fout) {
        perror("Error al crear el archivo en la carpeta Decodificacion");
        Liberar_Arbol(arbol);
        free(salida);
        return 1;
    }

    if (longitud_original > 0) {
        if (fwrite(salida, 1, (size_t)longitud_original, fout) != (size_t)longitud_original) {
            perror("Error al escribir el archivo decodificado");
            fclose(fout);
            Liberar_Arbol(arbol);
            free(salida);
            return 1;
        }
    }

    fclose(fout);
    Liberar_Arbol(arbol);
    free(salida);

    clock_t fin = clock();
    double tiempo_segundos = (double)(fin - inicio) / CLOCKS_PER_SEC;

    printf("Archivo decodificado guardado en (%s): %llu bytes (%.2f KB)\n",
           ruta_salida,
           (unsigned long long)longitud_original,
           (double)longitud_original / 1024.0);
    printf("Tiempo de ejecucion: %.6f segundos (%.3f ms)\n",
           tiempo_segundos, tiempo_segundos * 1000.0);

    return 0;
}
