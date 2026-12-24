"""Escribe UNICAMENTE en la particion recovery (y verifica releyendo).
Uso:  python recovery.py imagen.img      (restaurar: python recovery.py copia\\recovery.bin)
El programador firehose debe estar ya cargado y copia.py en la misma carpeta."""
import os, sys
import usb.core
import copia

def escribir(movil, ruta):
    datos = open(ruta, "rb").read()
    respaldo = os.path.join("copia", "recovery.bin")
    movil.configurar()
    tabla = {n: (ini, tam) for n, ini, tam in copia.particiones(movil.leer(0, 34))}
    ini, tam = tabla["recovery"]
    if not os.path.exists(respaldo) or os.path.getsize(respaldo) != tam * 512:
        sys.exit("Falta una copia completa en copia\\recovery.bin. No se escribe nada.")
    if datos[:8] != b"ANDROID!":
        sys.exit("El archivo no es una imagen de arranque Android. No se escribe nada.")
    if len(datos) > tam * 512:
        sys.exit("La imagen no cabe en recovery. No se escribe nada.")
    datos += bytes(-len(datos) % 512)
    n = len(datos) // 512
    movil.orden('<program SECTOR_SIZE_IN_BYTES="512" num_partition_sectors="%d" '
                'physical_partition_number="0" start_sector="%d"/>' % (n, ini))
    movil.respuesta()
    for p in range(0, len(datos), 16384):
        movil.sal.write(datos[p:p + 16384], 15000)
        movil.sal.write(b"", 15000)  # paquete vacio de fin de bloque, como hace edl
    movil.respuesta()
    if movil.leer(ini, n) != datos:
        sys.exit("ERROR: lo leido no coincide. Restaura copia\\recovery.bin")
    print("Escrito y verificado en recovery:", ruta)

if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    dev = usb.core.find(idVendor=0x05C6, idProduct=0x9008, backend=copia.backend())
    if dev is None:
        sys.exit("No veo el movil en EDL (05c6:9008)")
    escribir(copia.Movil(dev), sys.argv[1])
