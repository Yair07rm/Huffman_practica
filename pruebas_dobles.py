
import subprocess
import os
import csv
import shutil
import re
import filecmp

archivos = [
    ("TXT KB", "prueba3.txt"),
    ("TXT MB", "texto_mb.txt"),
    ("PNG KB", "imagen_kb.png"),
    ("PNG MB", "image.png"),
    ("XML KB", "datos_kb.xml"),
    ("XML MB", "datos_mb.xml"),
    ("PPTX KB", "pruebaN.pptx"),
    ("PPTX MB", "presentacion_mb.pptx")
]

os.makedirs("Resultados/Doble", exist_ok=True)

def ejecutar(programa, nombre):
    proceso = subprocess.run(
        ["./" + programa],
        input=nombre + "\n",
        text=True,
        capture_output=True,
        errors="replace"
    )

    print(proceso.stdout)

    if proceso.stderr:
        print(proceso.stderr)

    tiempo = re.search(
        r"([\d.]+)\s+segundos",
        proceso.stdout
    )

    if tiempo is None:
        raise RuntimeError("Error en " + programa)

    return float(tiempo.group(1)) * 1000

def limpiar(ruta):
    if os.path.exists(ruta):
        os.remove(ruta)

with open("Resultados/doble_compresion.csv",
          "w", newline="") as reporte:

    tabla = csv.writer(reporte)

    tabla.writerow([
        "Tipo",
        "Archivo",
        "Original_bytes",
        "Primera_compresion_bytes",
        "Segunda_compresion_bytes",
        "Compresion_adicional_pct",
        "Compresion_total_pct",
        "Segunda_codificacion_ms",
        "Primera_decodificacion_ms",
        "Segunda_decodificacion_ms",
        "Integridad_DAT",
        "Integridad_final"
    ])

    for tipo, nombre in archivos:

        print("\n" + "=" * 50)
        print("DOBLE COMPRESION:", tipo)
        print("=" * 50)

        etiqueta = tipo.replace(" ", "_")

        original = "Archivos/" + nombre

        primera = (
            "Resultados/" + etiqueta +
            "/codificacion.dat"
        )

        temporal = "doble_" + etiqueta + ".dat"

        entrada = "Archivos/" + temporal

        salida = "Codificacion/codificacion.dat"

        frecuencias = "Codificacion/frecuencias.txt"

        carpeta = "Resultados/Doble/" + etiqueta

        os.makedirs(carpeta, exist_ok=True)

        t0 = os.path.getsize(original)
        t1 = os.path.getsize(primera)

        shutil.copy2(primera, entrada)

        limpiar(salida)
        limpiar(frecuencias)

        # Segunda compresion
        tiempo_cod = ejecutar(
            "codificador", temporal
        )

        t2 = os.path.getsize(salida)

        shutil.copy2(
            salida,
            carpeta + "/codificacion.dat"
        )

        shutil.copy2(
            frecuencias,
            carpeta + "/frecuencias.txt"
        )

        # Primera descompresion
        recuperado_dat = (
            "Decodificacion/" + temporal
        )

        limpiar(recuperado_dat)

        tiempo_dec1 = ejecutar(
            "decodificador", temporal
        )

        integridad_dat = filecmp.cmp(
            primera,
            recuperado_dat,
            shallow=False
        )

        # Segunda descompresion
        shutil.copy2(recuperado_dat, salida)

        nombre_final = "doble_rec_" + nombre

        recuperado_final = (
            "Decodificacion/" + nombre_final
        )

        limpiar(recuperado_final)

        tiempo_dec2 = ejecutar(
            "decodificador", nombre_final
        )

        integridad_final = filecmp.cmp(
            original,
            recuperado_final,
            shallow=False
        )

        adicional = (1 - t2 / t1) * 100
        total = (1 - t2 / t0) * 100

        tabla.writerow([
            tipo,
            nombre,
            t0,
            t1,
            t2,
            round(adicional, 4),
            round(total, 4),
            round(tiempo_cod, 4),
            round(tiempo_dec1, 4),
            round(tiempo_dec2, 4),
            "Correcta" if integridad_dat else "Incorrecta",
            "Correcta" if integridad_final else "Incorrecta"
        ])

        reporte.flush()

        print("Compresion adicional:", round(adicional, 2), "%")
        print("Compresion total:", round(total, 2), "%")
        print("Integridad DAT:", integridad_dat)
        print("Integridad final:", integridad_final)

        os.remove(entrada)

print("\nPRUEBAS DOBLES FINALIZADAS")
print("Resultados/doble_compresion.csv")

