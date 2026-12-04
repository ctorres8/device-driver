#include <linux/init.h>
#include <linux/module.h>
#include <linux/cdev.h>
#include <linux/slab.h>
#include <linux/device.h>
#include <linux/printk.h>
#include <linux/of.h>
#include <linux/io.h>
#include <linux/version.h>
#include <linux/mod_devicetable.h>
#include <linux/platform_device.h>

#include "hw_regs.h"
#include "driver_common.h"

MODULE_LICENSE("Dual BSD/GPL");
MODULE_AUTHOR("Cristian Torres");
MODULE_DESCRIPTION("Driver dispositivo");
MODULE_VERSION("1.0");

/* Variables privadas de este archivo (Char Driver) */
static dev_t dev_number;
static struct cdev *p_cdev;
static struct class *cl;

/* Variable global compartida (declarada como extern en driver_common.h) */
struct host_controller_data Host_Controller;

/* Prototipos locales */
static int probe_function(struct platform_device *pdev);
//static int remove_function(struct platform_device *pdev);
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 11, 0)
static void remove_function(struct platform_device *pdev);
#else
static int remove_function(struct platform_device *pdev);
#endif

/* =========================================================
 * Tabla de compatibilidad con Device Tree y Platform Driver
 * ========================================================= */
static const struct of_device_id Mis_Dispositivos_Compatibles[] = {
    { .compatible = "ACME,XJ46-td3_v0" },
    {},
};
MODULE_DEVICE_TABLE(of, Mis_Dispositivos_Compatibles);

static struct platform_driver Mi_Host_Controller = {
    .probe  = probe_function,
    .remove = remove_function,
    .driver = {
        .name           = "Host_Controller",
        .of_match_table = of_match_ptr(Mis_Dispositivos_Compatibles),
    },
};

/* =========================================================
 * Probe y Remove (ciclo de vida del hardware)
 * ========================================================= */
static int probe_function(struct platform_device *pdev)
{
    int ret;
    uint32_t reg_val = 0x00;

    printk(KERN_ALERT "[PROBE] Ingreso a la función correctamente\n");

    /* 1. Mapeo de direcciones físicas de los módulos Clock y GPIO2 */
    Host_Controller.cm_per = ioremap(CM_PER, CM_PER_SIZE);
    if (!Host_Controller.cm_per)
    {
        printk(KERN_ERR "[PROBE] Error en ioremap Clock Module\n");
        return -ENOMEM;
    }

    Host_Controller.pointer_mem = ioremap(GPIO2, GPIO2_SIZE);
    if (!Host_Controller.pointer_mem)
    {
        printk(KERN_ERR "[PROBE] Error en ioremap GPIO2\n");
        iounmap(Host_Controller.cm_per);
        return -ENOMEM;
    }

    printk(KERN_INFO "[PROBE] Mapeo de direcciones exitoso.\n");

    /* 2. Configuro el Clock de GPIO2 y verifico el reset */
    reg_val = ioread32(Host_Controller.cm_per + CM_PER_GPIO2_CLKCTRL);
    reg_val |= CM_PER_GPIO2_CLKCTRL_MODULEMODE_EN | CM_PER_GPIO2_CLKCTRL_OPTCLK_EN;
    iowrite32(reg_val, Host_Controller.cm_per + CM_PER_GPIO2_CLKCTRL);

    reg_val = ioread32(Host_Controller.pointer_mem + GPIO_SYSSTATUS);
    if ((reg_val & 0x01) == 0)
    {
        printk(KERN_ERR "[PROBE] Error al realizar el reset de GPIO2\n");
        iounmap(Host_Controller.pointer_mem);
        iounmap(Host_Controller.cm_per);
        return -EIO;
    }

    printk(KERN_INFO "[PROBE] Clock habilitado y reset de GPIO2 exitoso.\n");

    /* 3. Inicializo el hardware específico del Tacómetro (en tacometro.c) */
    ret = tacometro_init_hw(pdev);
    if (ret < 0)
    {
        printk(KERN_ERR "[PROBE] Error al inicializar el tacómetro\n");
        iounmap(Host_Controller.pointer_mem);
        iounmap(Host_Controller.cm_per);
        return ret;
    }

    /* (Próximo paso: acá llamaremos a display_lcd_init_hw()) */

    /* 4. Creo el nodo /dev/DISPLAY ahora que el hardware está listo */
    if (IS_ERR(device_create(cl, &pdev->dev, dev_number, NULL, DEVICE_NAME)))
    {
        printk(KERN_ERR "[PROBE] No se pudo crear el dispositivo /dev/%s\n", DEVICE_NAME);
        tacometro_cleanup_hw();
        iounmap(Host_Controller.pointer_mem);
        iounmap(Host_Controller.cm_per);
        Host_Controller.pointer_mem = NULL;
        Host_Controller.cm_per = NULL;
        return -EINVAL;
    }

    printk(KERN_INFO "[PROBE] Nodo /dev/%s creado. Probe finalizado.\n", DEVICE_NAME);
    return 0;
}

//static int remove_function(struct platform_device *pdev)
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 11, 0)
static void remove_function(struct platform_device *pdev)
#else
static int remove_function(struct platform_device *pdev)
#endif
{
    printk(KERN_INFO "[REMOVE] Removiendo dispositivo y liberando recursos...\n");

    /* 1. Elimino el nodo /dev/DISPLAY */
    device_destroy(cl, dev_number);

    /* 2. Limpio los recursos del tacómetro (timer, IRQ y flags) */
    tacometro_cleanup_hw();

    /* (Próximo paso: acá llamaremos a display_lcd_cleanup_hw()) */

    /* 3. Desmapeo las direcciones virtuales de memoria */
    if (Host_Controller.pointer_mem)
    {
        iounmap(Host_Controller.pointer_mem);
        Host_Controller.pointer_mem = NULL;
    }

    if (Host_Controller.cm_per)
    {
        iounmap(Host_Controller.cm_per);
        Host_Controller.cm_per = NULL;
    }

    printk(KERN_INFO "[REMOVE] Recursos liberados correctamente.\n");
    
    //return 0;
    #if LINUX_VERSION_CODE < KERNEL_VERSION(6, 11, 0)
        return 0;
    #endif
}

/* =========================================================
 * Init y Exit del módulo (ciclo de vida del Char Driver)
 * ========================================================= */
static int __init Driver_init(void)
{
    int ret = 0;

    /* 1. Asigno un número de dispositivo (mayor y menor) */
    ret = alloc_chrdev_region(&dev_number, 0, 1, DEVICE_NAME);
    if (ret < 0)
    {
        printk(KERN_ERR "[INIT] No se pudo asignar Numero Mayor\n");
        return ret;
    }

    /* 2. Creo e inicializo la estructura cdev */
    p_cdev = cdev_alloc();
    if (!p_cdev)
    {
        printk(KERN_ERR "[INIT] No se pudo asignar memoria para cdev\n");
        unregister_chrdev_region(dev_number, 1);
        return -ENOMEM;
    }

    p_cdev->ops   = &fops_driver; // Definida en driver_fops.c
    p_cdev->owner = THIS_MODULE;
    p_cdev->dev   = dev_number;

    ret = cdev_add(p_cdev, dev_number, 1);
    if (ret < 0)
    {
        printk(KERN_ERR "[INIT] Error al agregar dispositivo\n");
        kfree(p_cdev);
        unregister_chrdev_region(dev_number, 1);
        return ret;
    }

    /* 3. Creo la clase */
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 4, 0)
    cl = class_create(CLASS_NAME);
#else
    cl = class_create(THIS_MODULE, CLASS_NAME);
#endif

    if (IS_ERR(cl))
    {
        printk(KERN_ERR "[INIT] No se pudo crear la clase\n");
        ret = PTR_ERR(cl);
        cdev_del(p_cdev);
        unregister_chrdev_region(dev_number, 1);
        return ret;
    }

    /* 4. Registro el platform driver (si hay match con el DT, corre probe_function) */
    ret = platform_driver_register(&Mi_Host_Controller);
    if (ret < 0)
    {
        printk(KERN_ERR "[INIT] Error al registrar el platform driver\n");
        class_destroy(cl);
        cdev_del(p_cdev);
        unregister_chrdev_region(dev_number, 1);
        return ret;
    }

    printk(KERN_INFO "[INIT] Modulo cargado exitosamente. Major: %d, Minor: %d\n",
           MAJOR(dev_number), MINOR(dev_number));

    return 0;
}

static void __exit Driver_exit(void)
{
    /* 1. Desregistro el platform driver (el kernel llama a remove_function) */
    platform_driver_unregister(&Mi_Host_Controller);

    /* 2. Destruyo la clase, cdev y libero los números mayor/menor */
    class_destroy(cl);
    cdev_del(p_cdev);
    unregister_chrdev_region(dev_number, 1);

    printk(KERN_INFO "[EXIT] Modulo desasociado correctamente.\n");
}

module_init(Driver_init);
module_exit(Driver_exit);