#ifndef DRIVER_COMMON_H
#define DRIVER_COMMON_H

#include <linux/fs.h>
#include <linux/timer.h>
#include <linux/interrupt.h>
#include <linux/types.h>
#include <linux/platform_device.h>

/*
#include <linux/init.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/uaccess.h> // Para copy_to_user y copy_from_user
#include <linux/cdev.h>
#include <linux/slab.h>
#include <linux/device.h>
#include <linux/printk.h>
#include <linux/interrupt.h>
#include <linux/of.h>
#include <linux/io.h>
#include <linux/timer.h>
#include <linux/jiffies.h>
#include <linux/types.h>
#include <linux/version.h>
#include <linux/mod_devicetable.h>
#include <linux/platform_device.h>
*/

/* =========================================================
 * Nombres del dispositivo y clase
 * ========================================================= */
#define DEVICE_NAME "DISPLAY"
#define CLASS_NAME  "TACOMETRO"


/* =========================================================
 * Estructura principal compartida entre todos los .c
 * ========================================================= */
struct host_controller_data {
    int irq;
    void *cm_per;
    void *pointer_mem;

    /* Variables del display LCD */
    struct timer_list lcd_timer;
    uint8_t           lcd_digitos[3]; /* [0]=Dígito 1 (izq), [1]=Dígito 2, [2]=Dígito 3 (der) */
    uint8_t           lcd_estado;     /* 0..7 (4 COM x 2 fases) */

    /* Variables del tacómetro */
    unsigned long pulsos;        // Contador de flancos de subida detectados
    uint16_t rpm_anterior;       // Muestra anterior para la media móvil
    uint16_t rpm_promedio;       // Valor que devuelve Device_read
    struct timer_list rpm_timer; // Timer de 2 segundos
};


/* Variables globales definidas en un .c y usadas en otros */
extern struct host_controller_data Host_Controller; // Se define en driver_main.c
extern struct file_operations fops_driver;          // Se define en driver_fops.c

/* =========================================================
 * Prototipos de funciones de tacometro.c
 * ========================================================= */
irqreturn_t Mi_handler_interrupt(int irq, void *dev_id);
void tacometro_timer_callback(struct timer_list *t);

int tacometro_init_hw(struct platform_device *pdev);
void tacometro_cleanup_hw(void);

int  lcd_init(void);
void lcd_exit(void);
void lcd_actualizar_valor(uint16_t dato_codificado);

#endif /* DRIVER_COMMON_H */
