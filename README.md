# Device Driver Linux – Tacómetro y Display LCD (TD3)

Driver de dispositivo de caracteres (*char driver* + *platform driver*) desarrollado para la materia **Técnicas Digitales 3**, orientado a la placa **BeagleBone Black (SoC AM335x)**.

El módulo gestiona la medición de velocidad angular (RPM) mediante un fotodiodo conectado por interrupción de hardware en `GPIO2` y el control de un display LCD de 3 dígitos sin controlador, exponiendo la interfaz al espacio de usuario a través de `/dev/DISPLAY`.

## Estructura del proyecto

* `driver_main.c` – Ciclo de vida del módulo (`init`/`exit`) y del *platform driver* (`probe`/`remove`), mapeo de memoria (`ioremap`) y habilitación de clock (`CM_PER`).
* `driver_fops.c` – Interfaz con espacio de usuario (`open`, `release`, `read`, `write`, `ioctl`).
* `tacometro.c` – Configuración del pin de entrada (`GPIO2_12`), debouncing, registro de IRQ y *kernel timer* de 2 segundos con media móvil de 2 muestras.
* `isr.c` – Rutina de atención de interrupción (ISR) por flanco de subida para el conteo de pulsos.
* `driver_common.h` – Estructura compartida (`Host_Controller`) y prototipos entre módulos.
* `hw_regs.h` – Direcciones físicas base, offsets de registros y máscaras del AM335x.
* `Makefile` – Compilación *out-of-tree* en un único módulo `mi_driver.ko`.

## Estado actual

- [x] Estructura base del Char Driver + Platform Driver compatible con Device Tree (`ACME,XJ46-td3_v0`).
- [x] Modularización en múltiples archivos `.c` / `.h`.
- [x] Bloque tacómetro: interrupción por flanco de subida, timer periódico de 2 s, media móvil y lectura mediante `read()`.
- [ ] Bloque Display LCD sin controlador (`display_lcd.c` y `write()`).
- [ ] Device Tree Overlay (`.dts`) y pruebas integrales en BeagleBone Black.

## Compilación y uso

```bash
# Compilar el módulo
make

# Cargar y verificar en el log del kernel
sudo insmod mi_driver.ko
sudo dmesg | tail -n 10

# Descargar el módulo
sudo rmmod mi_driver

# Limpiar archivos generados
make clean
```

# Autor
Cristian Torres