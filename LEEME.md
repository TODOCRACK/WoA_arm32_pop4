# UEFI para Alcatel Pop 4 (5051X, MSM8909) - v5

Funciona: lk2nd en recovery, UEFI Shell, pantalla, botones, microSD (lectura y escritura).
Falta: eMMC, USB, ACPI, Windows.

Arrancar: fastboot boot uefi-pop4-v5.img
Reponer lk2nd (tras arrancar Android): cargar el programador con edl "nop" y  python recovery.py lk2nd-pop4.img
(recovery.py necesita copia.py y la carpeta copia con recovery.bin)

## Compilar (Linux)
Bases: github.com/sonic011gamer/edk2-msm8226 (commit f8e1324)
       github.com/tianocore/edk2, rama edk2-stable202302
Las rutas de los scripts apuntan a /home/claude: hay que ajustarlas.
port.py adapta el repositorio y b.sh compila; mk.py crea la imagen (usa 0.dtb, 1.dtb y 2.dtb).

## Datos del hardware
RAM 0x80000000 (1 GB) | framebuffer 0x83200000 (24 bits) | GIC 0x0B000000 / 0x0B002000
Temporizador: irq 18, 19, 20, 17 | PS_HOLD 0x004AB000 | SDC2 0x07864000 | pines SDC2 0x01109000
Panel ili9881c_djn_hd_video | tactil Goodix
