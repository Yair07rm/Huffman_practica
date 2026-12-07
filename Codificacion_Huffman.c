#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>

#define CARPETA_ENTRADA "Archivos"
#define CARPETA_SALIDA  "Codificacion"

// Estructura empaquetada para agrupar byte con frecuencia
#pragma pack(push, 1)
typedef struct {
    uint8_t byte;
    uint64_t frecuencia;
} EntradaFrecuencia;
#pragma pack(pop)

// Estructura de cada nodo del árbol de Huffman
typedef struct Nodo {
    uint64_t frecuencia;
    uint8_t caracter;
    struct Nodo *hi0; // Hijo izquierdo (bit 0)
    struct Nodo *hd1; // Hijo derecho (bit 1)
} Nodo;

// Estructura principal que apunta a la raíz del árbol
typedef struct Arbol {
    Nodo *raiz;
    int cantidadNodos;
} Arbol;

// Reserva memoria e inicializa el árbol vacío
Arbol *Inicializar_Arbol(void) {
    Arbol *a = (Arbol *)malloc(sizeof(Arbol));
    if (!a) return NULL;

    a->cantidadNodos = 0;
    a->raiz = NULL;
    return a;
}

// Crea un nuevo nodo hoja o interno con sus hijos asignados
Nodo *Crear_Nodo(uint8_t byte, uint64_t frecuencia, Nodo *hi0, Nodo *hd1) {
    Nodo *nodazo = (Nodo *)malloc(sizeof(Nodo));
    if (!nodazo) return NULL;

    nodazo->hi0 = hi0;
    nodazo->hd1 = hd1;
    nodazo->frecuencia = frecuencia;
    nodazo->caracter = byte;
    return nodazo;
}

// Libera en postorden todos los nodos del árbol
void Liberar_Nodos(Nodo *raiz) {
    if (!raiz) return;
    Liberar_Nodos(raiz->hi0);
    Liberar_Nodos(raiz->hd1);
    free(raiz);
}

// Libera la memoria de toda la estructura Arbol
void Liberar_Arbol(Arbol *arbol) {
    if (!arbol) return;
    Liberar_Nodos(arbol->raiz);
    free(arbol);
}

// Función para quitar acentos y ñ en archivos UTF-8
size_t quitar_acentos_utf8(unsigned char *datos, size_t len) {
    size_t j = 0;
    unsigned char siguiente;
    unsigned char reemplazo;

    for (size_t i = 0; i < len; i++) {
        // En UTF-8, las letras con acento del español empiezan con 0xC3
        if (datos[i] == 0xC3 && (i + 1) < len) {
            siguiente = datos[i + 1];
            reemplazo = 0;

            switch (siguiente) {
                case 0xA1: case 0xA0: case 0xA4: reemplazo = 'a'; break; // á, à, ä
                case 0x81: case 0x80: case 0x84: reemplazo = 'A'; break; // Á, À, Ä
                case 0xA9: case 0xA8: case 0xAB: reemplazo = 'e'; break; // é, è, ë
                case 0x89: case 0x88: case 0x8B: reemplazo = 'E'; break; // É, È, Ë
                case 0xAD: case 0xAC: case 0xAF: reemplazo = 'i'; break; // í, ì, ï
                case 0x8D: case 0x8C: case 0x8F: reemplazo = 'I'; break; // Í, Ì, Ï
                case 0xB3: case 0xB2: case 0xB6: reemplazo = 'o'; break; // ó, ò, ö
                case 0x93: case 0x92: case 0x96: reemplazo = 'O'; break; // Ó, Ò, Ö
                case 0xBA: case 0xB9: case 0xBC: reemplazo = 'u'; break; // ú, ù, ü
                case 0x9A: case 0x99: case 0x9C: reemplazo = 'U'; break; // Ú, Ù, Ü
                case 0xB1: reemplazo = 'n'; break; // ñ
                case 0x91: reemplazo = 'N'; break; // Ñ
            }

            if (reemplazo != 0) {
                datos[j++] = reemplazo;
                i++; // Saltamos el segundo byte del carácter UTF-8
                continue;
            }
        }
        // Si no es acento, copiamos el byte normal
        datos[j++] = datos[i];
    }

    // Retorna la nueva longitud tras reducir caracteres de 2 bytes a 1
    return j;
}

// Función para leer el archivo completo en memoria dinámica
unsigned char *leer_todo(const char *ruta, size_t *out_len) {
    FILE *fp = fopen(ruta, "rb");
    long tam;
    size_t alloc_size;
    size_t leidos;
    unsigned char *buf;

    if (!fp) return NULL;

    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return NULL;
    }

    tam = ftell(fp);
    if (tam < 0) {
        fclose(fp);
        return NULL;
    }

    if (fseek(fp, 0, SEEK_SET) != 0) {
        fclose(fp);
        return NULL;
    }

    alloc_size = (tam > 0) ? (size_t)tam : 1;
    buf = malloc(alloc_size);
    if (!buf) {
        fclose(fp);
        return NULL;
    }

    leidos = 0;
    if (tam > 0) {
        leidos = fread(buf, 1, (size_t)tam, fp);
        if (leidos != (size_t)tam) {
            free(buf);
            fclose(fp);
            return NULL;
        }
    }

    fclose(fp);
    if (out_len) *out_len = leidos;
    return buf;
}

// Genera el archivo frecuencias.txt con formato: caracter | #aparicion | código binario
int frecuencias(const char *ruta_salida, const unsigned long long ascii[256], char tabla[256][256]) {
    FILE *p = fopen(ruta_salida, "w");
    if (!p) {
        perror("Error al crear frecuencias.txt");
        return 0;
    }

    // Encabezado opcional (puedes comentar esta línea si no lo deseas)
    fprintf(p, "caracter | #aparicion | codigo binario\n");

    // Escribe solo los bytes que aparecieron al menos una vez
    for (int k = 0; k < 256; k++) {
        if (ascii[k] == 0) continue;

        if (k == '\n') {
            fprintf(p, "\\n | %llu | %s\n", ascii[k], tabla[k]);
        } else if (k == '\r') {
            fprintf(p, "\\r | %llu | %s\n", ascii[k], tabla[k]);
        } else if (k == '\t') {
            fprintf(p, "\\t | %llu | %s\n", ascii[k], tabla[k]);
        } else if (k == ' ') {
            fprintf(p, "ESPACIO | %llu | %s\n", ascii[k], tabla[k]);
        } else {
            fprintf(p, "%c | %llu | %s\n", (char)k, ascii[k], tabla[k]);
        }
    }
    fclose(p);
    return 1;
}

// Genera el archivo codificacion.dat con el encabezado y los bits empaquetados
int codificacion(const char *ruta_salida, const unsigned long long ascii[256], const unsigned char *datos, size_t len, char tabla[256][256]) {
    FILE *p = fopen(ruta_salida, "wb");
    if (!p) {
        perror("Error al crear codificacion.dat");
        return 0;
    }

    // 1. Cuenta cuántos símbolos distintos hay
    uint16_t total_simbolos = 0;
    for (int k = 0; k < 256; k++) {
        if (ascii[k] > 0) total_simbolos++;
    }

    // 2. Escribe encabezado: cantidad de símbolos y tamaño original
    uint64_t longitud_original = (uint64_t)len;
    fwrite(&total_simbolos, sizeof(uint16_t), 1, p);
    fwrite(&longitud_original, sizeof(uint64_t), 1, p);

    // 3. Escribe la tabla de frecuencias para reconstruir el árbol al decodificar
    for (int k = 0; k < 256; k++) {
        if (ascii[k] == 0) continue;

        EntradaFrecuencia entrada;
        entrada.byte = (uint8_t)k;
        entrada.frecuencia = (uint64_t)ascii[k];
        fwrite(&entrada, sizeof(EntradaFrecuencia), 1, p);
    }

    // 4. Empaqueta los bits de 8 en 8 en un byte y los escribe en el archivo
    uint8_t byte_buffer = 0;
    int bits_llenados = 0;

    for (size_t i = 0; i < len; i++) {
        const char *codigo = tabla[datos[i]];
        for (size_t j = 0; codigo[j] != '\0'; j++) {
            byte_buffer <<= 1;
            if (codigo[j] == '1') {
                byte_buffer |= 1;
            }
            bits_llenados++;

            if (bits_llenados == 8) {
                fwrite(&byte_buffer, sizeof(uint8_t), 1, p);
                byte_buffer = 0;
                bits_llenados = 0;
            }
        }
    }

    if (bits_llenados > 0) {
        byte_buffer <<= (8 - bits_llenados);
        fwrite(&byte_buffer, sizeof(uint8_t), 1, p);
    }

    fclose(p);
    return 1;
}

// Consulta e imprime el peso del archivo comprimido
void mostrar_peso_comprimido(const char *ruta_comprimido) {
    FILE *fp = fopen(ruta_comprimido, "rb");
    if (!fp) {
        perror("Error al consultar el peso del archivo comprimido");
        return;
    }

    if (fseek(fp, 0, SEEK_END) != 0) {
        perror("Error al buscar el final del archivo comprimido");
        fclose(fp);
        return;
    }

    long tam = ftell(fp);
    fclose(fp);

    if (tam < 0) {
        perror("Error al obtener el tamano del archivo comprimido");
        return;
    }

    printf("Peso del archivo comprimido (%s): %ld bytes (%.2f KB)\n", ruta_comprimido, tam, (double)tam / 1024.0);
}

// Ordena el arreglo de apuntadores a Nodo de menor a mayor frecuencia (inserción estable)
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

// Recorre el árbol desde la raíz y guarda la cadena de '0' y '1' de cada hoja
void generar_codigos(Nodo *raiz, char tabla[256][256], char camino[], int profundidad) {
    if (!raiz) return;

    if (raiz->hi0 == NULL && raiz->hd1 == NULL) {
        if (profundidad == 0) {
            tabla[raiz->caracter][0] = '0';
            tabla[raiz->caracter][1] = '\0';
        } else {
            camino[profundidad] = '\0';
            strcpy(tabla[raiz->caracter], camino);
        }
        return;
    }

    if (raiz->hi0) {
        camino[profundidad] = '0';
        generar_codigos(raiz->hi0, tabla, camino, profundidad + 1);
    }

    if (raiz->hd1) {
        camino[profundidad] = '1';
        generar_codigos(raiz->hd1, tabla, camino, profundidad + 1);
    }
}

int main(void) {
    clock_t inicio = clock();

    Arbol *arbol = Inicializar_Arbol();
    Nodo *listaArboles[256];
    char nombre_archivo[512];
    char ruta_entrada[1024];
    char ruta_frecuencias[1024];
    char ruta_codificacion[1024];
    unsigned long long ascii[256] = {0};
    unsigned char *datos;
    int cantidad = 0;
    size_t len = 0;
    char tabla[256][256] = {{0}};
    char camino[256];

    if (!arbol) {
        perror("Error de memoria al inicializar el arbol");
        return 1;
    }

    printf("Ingresa el nombre del archivo con extension: ");
    if (!fgets(nombre_archivo, sizeof(nombre_archivo), stdin)) {
        Liberar_Arbol(arbol);
        return 1;
    }
    nombre_archivo[strcspn(nombre_archivo, "\r\n")] = '\0';

    snprintf(ruta_entrada, sizeof(ruta_entrada), "Archivos\\%s", nombre_archivo);
    snprintf(ruta_frecuencias, sizeof(ruta_frecuencias), "Codificacion\\frecuencias.txt");
    snprintf(ruta_codificacion, sizeof(ruta_codificacion), "Codificacion\\codificacion.dat");

    // Carga el contenido del archivo en memoria desde la carpeta de entrada
    datos = leer_todo(ruta_entrada, &len);
    if (!datos) {
        perror("Error al leer el archivo");
        Liberar_Arbol(arbol);
        return 1;
    }

    printf("Peso del archivo original (%s): %zu bytes (%.2f KB)\n", ruta_entrada, len, (double)len / 1024.0);

    // Quita acentos si es un archivo de texto
    if (strstr(nombre_archivo, ".txt") != NULL) {
        len = quitar_acentos_utf8(datos, len);
    }

    // Cuenta la frecuencia de aparición de cada byte (0-255) en el archivo
    for (size_t i = 0; i < len; i++) {
        ascii[datos[i]]++;
    }

    // -----------------------CREACION DEL ARBOL HUFFMAN-----------------------
    for (int x = 0; x < 256; x++) {
        if (ascii[x] > 0) {
            Nodo *hoja = Crear_Nodo((uint8_t)x, ascii[x], NULL, NULL);
            if (!hoja) {
                perror("Error de memoria al crear nodo hoja");
                for (int i = 0; i < cantidad; i++) Liberar_Nodos(listaArboles[i]);
                free(datos);
                Liberar_Arbol(arbol);
                return 1;
            }
            listaArboles[cantidad] = hoja;
            cantidad++;
            arbol->cantidadNodos++;
        }
    }

    // Ordena y fusiona los dos menores hasta que quede un solo nodo
    while (cantidad > 1) {
        ordenamiento(listaArboles, cantidad);

        uint64_t suma = listaArboles[0]->frecuencia + listaArboles[1]->frecuencia;
        Nodo *padre = Crear_Nodo(0, suma, listaArboles[0], listaArboles[1]);
        if (!padre) {
            perror("Error de memoria al crear nodo padre");
            for (int i = 0; i < cantidad; i++) Liberar_Nodos(listaArboles[i]);
            free(datos);
            Liberar_Arbol(arbol);
            return 1;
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

    // Genera el diccionario de códigos binarios a partir del árbol
    generar_codigos(arbol->raiz, tabla, camino, 0);

    // Creación del archivo frecuencias.txt en la carpeta de salida
    if (!frecuencias(ruta_frecuencias, ascii, tabla)) {
        free(datos);
        Liberar_Arbol(arbol);
        return 1;
    }

    // Creación del archivo codificacion.dat en la carpeta de salida
    if (!codificacion(ruta_codificacion, ascii, datos, len, tabla)) {
        free(datos);
        Liberar_Arbol(arbol);
        return 1;
    }

    // Imprime el peso del archivo ya comprimido
    mostrar_peso_comprimido(ruta_codificacion);

    // Libera toda la memoria dinámica
    free(datos);
    Liberar_Arbol(arbol);

    clock_t fin = clock();
    double tiempo_segundos = (double)(fin - inicio) / CLOCKS_PER_SEC;
    printf("\nTiempo de ejecucion: %.6f segundos (%.3f ms)\n",
           tiempo_segundos, tiempo_segundos * 1000.0);

    return 72;
}