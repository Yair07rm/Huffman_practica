# Algoritmo voraz de Huffman

## Descripción

Proyecto académico desarrollado en lenguaje C para la Escuela Superior de Cómputo (ESCOM) del Instituto Politécnico Nacional (IPN).

El programa implementa el algoritmo voraz de Huffman para la compresión y descompresión de archivos sin pérdida de información.

## Características

- Compresión de archivos de texto y binarios.
- Construcción del árbol de Huffman.
- Ordenamiento por inserción.
- Generación de códigos binarios.
- Empaquetamiento de bits.
- Reconstrucción del archivo original.
- Medición de tiempos de ejecución.
- Compresión simple y doble.
- Verificación de integridad.

## Requisitos

- Compilador GCC o Clang.
- Python 3 para las pruebas automatizadas.
- Terminal de comandos.

## Compilación

```bash
gcc -Wall -Wextra Codificacion_Huffman.c -o codificador
gcc -Wall -Wextra Decodificacion_Huffman.c -o decodificador
```

## Ejecución del codificador

```bash
./codificador
```

El archivo original debe encontrarse en la carpeta `Archivos`.

El programa genera:

- `Codificacion/codificacion.dat`
- `Codificacion/frecuencias.txt`

## Ejecución del decodificador

```bash
./decodificador
```

El archivo recuperado se almacena en la carpeta `Decodificacion`.

## Pruebas automatizadas

```bash
python3 pruebas.py
python3 pruebas_dobles.py
```

Se realizaron ocho pruebas experimentales utilizando archivos TXT, PNG, XML y PPTX de tamaños en KB y MB.

## Complejidad computacional

Considerando un alfabeto fijo de 256 valores posibles:

| Algoritmo | Complejidad temporal | Complejidad espacial |
|---|---|---|
| Codificación | O(n) | O(n) |
| Decodificación | O(n) | O(n) |

Donde n representa la cantidad de bytes del archivo original.

## Resultados experimentales

Los resultados se encuentran en:

- `Resultados/resultados.csv`
- `Resultados/doble_compresion.csv`

## Conclusión

El algoritmo de Huffman permite reducir el tamaño de archivos con patrones de frecuencia favorables, conservando su información original. Los archivos previamente comprimidos pueden presentar reducciones mínimas o incrementos de tamaño debido al encabezado y a la información necesaria para reconstruir el árbol.# Huffman_practica
Proyecto final de Análisis y Diseño de Algoritmos. Implementación del algoritmo voraz de Huffman en lenguaje C para la compresión y descompresión de archivos de cualquier tipo.
