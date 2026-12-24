# WoA_arm32_pop4
Futuro port de Windows 10 ARM32 (Build 10.0.15035.0) (proveniente del Lumia 550) para el Alcatel POP4

BIOS UEFI EXPERIMENTAL arrancable con la imagen fastboot de mi R.E.P.O (basada en EDEKA II)
Versión V5 (Con log de botones en pantalla :P)
(EN PRUEBAS, AUN NO FUNCIONA DE FORMA COMPLETA)

UEFI para Alcatel Pop 4 (5051X, MSM8909) - v5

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


Comparativa Técnica
| Componente | Microsoft Lumia 550 | Alcatel POP 4 (5051X) |
|---|---|---|
| **SoC** | Qualcomm Snapdragon 210 (MSM8909) | Qualcomm Snapdragon 210 (MSM8909) |
| **Arquitectura CPU** | ARMv7-A, 32 bits | ARMv7-A, 32 bits |
| **Núcleos CPU** | 4 × ARM Cortex-A7 | 4 × ARM Cortex-A7 |
| **Frecuencia CPU** | 1,1 GHz | 1,1 GHz |
| **Litografía** | 28 nm | 28 nm |
| **GPU** | Qualcomm Adreno 304 | Qualcomm Adreno 304 |
| **Frecuencia GPU** | 400 MHz (referencia del SoC) | 400 MHz (referencia del SoC) |
| **Controlador RAM** | LPDDR2 / LPDDR3 | LPDDR2 / LPDDR3 |
| **RAM instalada** | 1 GB (tipo exacto sin verificar) | 1 GB LPDDR3 |
| **Frecuencia máxima del controlador RAM** | 533 MHz | 533 MHz |
| **Interfaz de almacenamiento** | eMMC 4.5 | eMMC 4.5 |
| **Capacidad eMMC** | 8 GB | 8 GB |
| **Fabricante del chip eMMC** | Sin identificar | Sin identificar |
| **Tecnología de pantalla** | LCD IPS | LCD IPS |
| **Fabricante del panel LCD** | Sin identificar | Sin identificar |
| **Modelo del panel LCD** | Sin identificar | Sin identificar |
| **Tamaño del panel** | 4,7 pulgadas | 5,0 pulgadas |
| **Tipo de pantalla táctil** | Capacitiva multitáctil | Capacitiva multitáctil |
| **Cámara trasera** | CMOS de 5 MP | CMOS de 8 MP |
| **Modelo del sensor trasero** | Sin verificar | Sin verificar |
| **Formato óptico del sensor trasero** | 1/4" | Sin verificar |
| **Apertura trasera** | f/2.4 | f/2.0 |
| **Enfoque trasero** | Automático | Automático |
| **Cámara delantera** | 2 MP | 5 MP |
| **Modelo del sensor delantero** | Sin verificar | Sin verificar |
| **Apertura delantera** | f/2.8 | Sin verificar |
| **Flash** | LED trasero | LED trasero y delantero |
| **Módem integrado** | Qualcomm Snapdragon X5 LTE | Qualcomm Snapdragon X5 LTE |
| **Categoría LTE** | Cat. 4 | Cat. 4 |
| **Bluetooth** | 4.1 | 4.0 |
| **Interfaz USB** | USB 2.0 | USB 2.0 |
| **Batería** | Li-Ion extraíble, 2100 mAh | Li-Ion extraíble, 2500 mAh |
| **Sistema operativo original** | Windows 10 Mobile | Android 6.0 Marshmallow |

