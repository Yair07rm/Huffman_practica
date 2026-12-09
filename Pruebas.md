# Pruebas experimentales del algoritmo de Huffman

## 1. Objetivo

Evaluar el rendimiento del algoritmo voraz de Huffman mediante la compresión y descompresión de diferentes tipos de archivos, considerando su tamaño, porcentaje de compresión, tiempo de ejecución e integridad.

## 2. Archivos utilizados

| Formato | Tamaño | Archivo |
|---|---|---|
| TXT | KB | prueba3.txt |
| TXT | MB | texto_mb.txt |
| PNG | KB | imagen_kb.png |
| PNG | MB | image.png |
| XML | KB | datos_kb.xml |
| XML | MB | datos_mb.xml |
| PPTX | KB | pruebaN.pptx |
| PPTX | MB | presentacion_mb.pptx |

## 3. Metodología

Para cada archivo se realizaron las siguientes operaciones:

1. Medición del tamaño original.
2. Codificación mediante el algoritmo de Huffman.
3. Medición del tamaño comprimido.
4. Registro del tiempo de codificación.
5. Decodificación del archivo.
6. Registro del tiempo de decodificación.
7. Comparación byte a byte con el archivo original.
8. Aplicación de una segunda compresión.
9. Recuperación y verificación del archivo original.

## 4. Fórmulas utilizadas

Porcentaje de compresión:

C = (1 - Tamaño comprimido / Tamaño original) × 100

Porcentaje de compresión adicional:

CA = (1 - Segunda compresión / Primera compresión) × 100

Porcentaje de compresión total:

CT = (1 - Segunda compresión / Tamaño original) × 100

Un porcentaje negativo indica un incremento en el tamaño del archivo.

Los tamaños comprimidos consideran el archivo DAT, incluyendo su encabezado, pero excluyen el archivo auxiliar de frecuencias.

## 5. Ejecución de las pruebas

Compilar los programas:

```bash
gcc -Wall -Wextra Codificacion_Huffman.c -o codificador
gcc -Wall -Wextra Decodificacion_Huffman.c -o decodificador
```

Ejecutar las pruebas de compresión simple:

```bash
python3 pruebas.py
```

Ejecutar las pruebas de doble compresión:

```bash
python3 pruebas_dobles.py
```

## 6. Resultados

Los resultados experimentales se encuentran disponibles en:

- [Compresión simple](Resultados/resultados.csv)
- [Doble compresión](Resultados/doble_compresion.csv)

## 7. Interpretación de resultados

Los archivos TXT y XML presentan porcentajes favorables de compresión debido a la repetición y distribución de sus símbolos.

Los archivos PNG y PPTX presentan reducciones menores o incrementos de tamaño debido a que sus formatos ya utilizan mecanismos de compresión.

La doble compresión puede reducir adicionalmente algunos archivos, pero no garantiza una mejora en todos los casos.

## 8. Limitaciones experimentales

- Se realizó una ejecución por cada caso.
- Los tiempos pueden variar según el equipo utilizado.
- Algunos archivos de prueba fueron generados artificialmente.
- El porcentaje de compresión depende de la distribución de frecuencias de los bytes.

## 9. Conclusión

El algoritmo de Huffman permite realizar compresión sin pérdida de información. Su eficiencia depende de las características del archivo original y de la distribución de frecuencias de sus símbolos.

Las pruebas permiten comprobar el funcionamiento del cod
