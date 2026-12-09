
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

os.makedirs("Resultados", exist_ok=True)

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
        raise RuntimeError("No se obtuvo el tiempo de ejecucion")

    return float(tiempo.group(1))

with open("Resultados/resultados.csv", "w", newline="") as reporte:

    tabla = csv.writer(reporte)

    tabla.writerow([
        "Tipo",
        "Archivo",
        "Original_bytes",
        "Comprimido_bytes",
        "Compresion_porcentaje",
        "Codificacion_ms",
        "Decodificacion_ms",
        "Recuperado_bytes",
        "Integridad"
    ])

    for tipo, nombre in archivos:

        print("\n" + "=" * 50)
        print("PRUEBA:", tipo, nombre)
        print("=" * 50)

        original = "Archivos/" + nombre
        comprimido = "Codificacion/codificacion.dat"
        frecuencias = "Codificacion/frecuencias.txt"
        recuperado = "Decodificacion/" + nombre

        for ruta in [comprimido, frecuencias, recuperado]:
            if os.path.exists(ruta):
                os.remove(ruta)

        inicial = os.path.getsize(original)

        tiempo_cod = ejecutar("codificador", nombre)

        final = os.path.getsize(comprimido)

        porcentaje = (1 - final / inicial) * 100

        carpeta = "Resultados/" + tipo.replace(" ", "_")
        os.makedirs(carpeta, exist_ok=True)

        shutil.copy2(comprimido, carpeta)
        shutil.copy2(frecuencias, carpeta)

        tiempo_dec = ejecutar("decodificador", nombre)

        peso_recuperado = os.path.getsize(recuperado)

        iguales = filecmp.cmp(
            original,
            recuperado,
            shallow=False
        )

        integridad = "Correcta" if iguales else "Incorrecta"

        tabla.writerow([
            tipo,
            nombre,
            inicial,
            final,
            round(porcentaje, 4),
            round(tiempo_cod * 1000, 4),
            round(tiempo_dec * 1000, 4),
            peso_recuperado,
            integridad
        ])

        reporte.flush()

        print("Compresion:", round(porcentaje, 2), "%")
        print("Integridad:", integridad)

print("\nPRUEBAS FINALIZADAS")
print("Resultados guardados en Resultados/resultados.csv")

