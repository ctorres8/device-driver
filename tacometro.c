#include <linux/io.h>
#include <linux/timer.h>
#include <linux/jiffies.h>
#include <linux/platform_device.h>
#include <linux/printk.h>
#include <linux/version.h>

#include "hw_regs.h"
#include "driver_common.h"

/* =========================================================
 * Callback del Kernel Timer (se dispara cada 2 segundos)
 * ========================================================= */
void tacometro_timer_callback(struct timer_list *t)
{
    uint16_t rpm_actual;

    /* 1. Calculo RPM de los últimos 2 seg (si es 1 pulso por vuelta: pulsos * 30) */
    rpm_actual = Host_Controller.pulsos * 30;

    /* 2. Reseteo el contador para empezar la próxima ventana de 2 seg */
    Host_Controller.pulsos = 0;

    /* 3. Media móvil de 2 muestras */
    Host_Controller.rpm_promedio = (rpm_actual + Host_Controller.rpm_anterior) / 2;
    Host_Controller.rpm_anterior = rpm_actual;

    /* 4. Vuelvo a disparar el timer para dentro de 2 segundos */
    mod_timer(&Host_Controller.rpm_timer, jiffies + msecs_to_jiffies(2000));
}

/* =========================================================
 * Inicialización del hardware del tacómetro (llamada desde probe)
 * ========================================================= */
int tacometro_init_hw(struct platform_device *pdev)
{
    uint32_t reg_val;
    int ret;

    /* 1. Configuro el pin como Entrada */
    reg_val = ioread32(Host_Controller.pointer_mem + GPIO_OE);
    reg_val |= (1 << MI_PIN_GPIO);
    iowrite32(reg_val, Host_Controller.pointer_mem + GPIO_OE);
    printk(KERN_INFO "[TACOMETRO] Pin %d configurado como entrada.\n", MI_PIN_GPIO);

    /* 2. Configuro el debouncing en el pin de entrada */
    iowrite32(DEBOUNCETIME & 0xFF, Host_Controller.pointer_mem + GPIO_DEBOUNCINGTIME);

    reg_val = ioread32(Host_Controller.pointer_mem + GPIO_DEBOUNCENABLE);
    reg_val |= (1 << MI_PIN_GPIO);
    iowrite32(reg_val, Host_Controller.pointer_mem + GPIO_DEBOUNCENABLE);
    printk(KERN_INFO "[TACOMETRO] Debouncing configurado para el pin %d\n", MI_PIN_GPIO);

    /* 3. Configuro las interrupciones de GPIO2 */
    // a. Deshabilito interrupciones del pin mientras configuro
    iowrite32((1 << MI_PIN_GPIO), Host_Controller.pointer_mem + GPIO_IRQSTATUS_CLR_0);

    // b. Desactivo detección por nivel y por flanco de bajada
    reg_val = ioread32(Host_Controller.pointer_mem + GPIO_LEVELDETECT_0);
    reg_val &= ~(1 << MI_PIN_GPIO);
    iowrite32(reg_val, Host_Controller.pointer_mem + GPIO_LEVELDETECT_0);

    reg_val = ioread32(Host_Controller.pointer_mem + GPIO_LEVELDETECT_1);
    reg_val &= ~(1 << MI_PIN_GPIO);
    iowrite32(reg_val, Host_Controller.pointer_mem + GPIO_LEVELDETECT_1);

    reg_val = ioread32(Host_Controller.pointer_mem + GPIO_FALLINGDETECT);
    reg_val &= ~(1 << MI_PIN_GPIO);
    iowrite32(reg_val, Host_Controller.pointer_mem + GPIO_FALLINGDETECT);

    // c. Activo detección por flanco de subida
    reg_val = ioread32(Host_Controller.pointer_mem + GPIO_RISINGDETECT);
    reg_val |= (1 << MI_PIN_GPIO);
    iowrite32(reg_val, Host_Controller.pointer_mem + GPIO_RISINGDETECT);

    // d. Limpio cualquier interrupción pendiente
    iowrite32((1 << MI_PIN_GPIO), Host_Controller.pointer_mem + GPIO_IRQSTATUS_0);

    /* 4. Obtengo y registro la IRQ del Device Tree */
    Host_Controller.irq = platform_get_irq(pdev, 0);
    if (Host_Controller.irq < 0)
    {
        printk(KERN_ERR "[TACOMETRO] Fallo al obtener IRQ del Device Tree\n");
        return Host_Controller.irq;
    }

    ret = request_irq(Host_Controller.irq, Mi_handler_interrupt, IRQF_TRIGGER_RISING, pdev->name, NULL);
    if (ret < 0)
    {
        printk(KERN_ERR "[TACOMETRO] Error al registrar IRQ\n");
        return ret;
    }

    /* 5. Habilito finalmente la IRQ en el hardware (línea 0) */
    iowrite32((1 << MI_PIN_GPIO), Host_Controller.pointer_mem + GPIO_IRQSTATUS_SET_0);
    printk(KERN_INFO "[TACOMETRO] Interrupciones de GPIO2 configuradas en pin %d\n", MI_PIN_GPIO);

    /* 6. Inicializo variables y arranco el timer de 2 segundos */
    Host_Controller.pulsos = 0;
    Host_Controller.rpm_anterior = 0;
    Host_Controller.rpm_promedio = 0;

    timer_setup(&Host_Controller.rpm_timer, tacometro_timer_callback, 0);
    mod_timer(&Host_Controller.rpm_timer, jiffies + msecs_to_jiffies(2000));

    return 0;
}

/* =========================================================
 * Limpieza de recursos del tacómetro (llamada desde remove)
 * ========================================================= */
void tacometro_cleanup_hw(void)
{
    /* 1. Freno el timer de forma segura */
    //del_timer_sync(&Host_Controller.rpm_timer);
    #if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 2, 0)
        timer_delete_sync(&Host_Controller.rpm_timer);
    #else
        del_timer_sync(&Host_Controller.rpm_timer);
    #endif

    printk(KERN_INFO "[TACOMETRO] Timer detenido.\n");

    /* 2. Deshabilito interrupciones en el hardware (GPIO2) antes de soltar la IRQ */
    if (Host_Controller.pointer_mem)
    {
        iowrite32((1 << MI_PIN_GPIO), Host_Controller.pointer_mem + GPIO_IRQSTATUS_CLR_0);
        iowrite32((1 << MI_PIN_GPIO), Host_Controller.pointer_mem + GPIO_IRQSTATUS_0);
        printk(KERN_INFO "[TACOMETRO] Interrupciones deshabilitadas y flags limpiados.\n");
    }

    /* 3. Libero la IRQ */
    if (Host_Controller.irq >= 0)
    {
        free_irq(Host_Controller.irq, NULL);
        printk(KERN_INFO "[TACOMETRO] IRQ liberada.\n");
    }
}
