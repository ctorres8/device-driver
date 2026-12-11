#include <linux/module.h>   // Para THIS_MODULE
#include <linux/fs.h>       // Para struct file_operations, inode, file
#include <linux/uaccess.h>  // Para copy_to_user y copy_from_user
#include <linux/printk.h>

#include "driver_common.h"

static int Device_open(struct inode *inode, struct file *filp);
static int Device_close(struct inode *inode, struct file *filp);
static ssize_t Device_read(struct file *filp, char __user *buff, size_t count, loff_t *offp);
static ssize_t Device_write(struct file *filp, const char __user *buff, size_t count, loff_t *offp);
static long Device_ioctl(struct file *filp, unsigned int cmd, unsigned long arg);

/* =========================================================
 * Tabla de operaciones (SIN static para que la vea driver_main.c)
 * ========================================================= */
struct file_operations fops_driver = {
    .owner          = THIS_MODULE,
    .open           = Device_open,
    .release        = Device_close,
    .read           = Device_read,
    .write          = Device_write,
    .unlocked_ioctl = Device_ioctl,
};

/* =========================================================
 * Funciones de File Operations (internas de este archivo)
 * ========================================================= */
static int Device_open(struct inode *inode, struct file *filp)
{
    printk(KERN_INFO "[DRIVER] Dispositivo abierto\n");
    return 0;
}

static int Device_close(struct inode *inode, struct file *filp)
{
    printk(KERN_INFO "[DRIVER] Dispositivo cerrado\n");
    return 0;
}

static ssize_t Device_read(struct file *filp, char __user *buff, size_t count, loff_t *offp)
{
    /* Verifico que el buffer del usuario tenga espacio para recibir 2 bytes */
    if (count < sizeof(uint16_t))
        return -EINVAL;

    /* Copio de forma segura las RPM promediadas hacia el espacio de usuario */
    if (copy_to_user(buff, &Host_Controller.rpm_promedio, sizeof(uint16_t)))
        return -EFAULT;

    /* Retorno la cantidad de bytes leídos */
    return sizeof(uint16_t);
}

static ssize_t Device_write(struct file *filp, const char __user *buff, size_t count, loff_t *offp)
{
    uint16_t dato_recibido;

    if (count < sizeof(uint16_t)) //  Verifico que el usuario envíe al menos 2 bytes
        return -EINVAL;

    if (copy_from_user(&dato_recibido, buff, sizeof(uint16_t))) //Copio el dato desde el espacio del usuario hacia el espacio del kernel
        return -EFAULT;

    if (dato_recibido > 1999) //valido el rango: 0..999 (RPM) o 1000..1999 (A00..A99)
        return -EINVAL;

    lcd_actualizar_valor(dato_recibido); // Actualizo los dígitos que está barriendo el tiemr del LCD

    return sizeof(uint16_t); //retorno la cantidad de bytes procesados
}

static long Device_ioctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
    printk(KERN_INFO "[DRIVER] IOCTL ejecutado\n");
    return 0;
}

