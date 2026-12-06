#include <linux/kernel.h>
#include <linux/io.h>
#include <linux/timer.h>
#include <linux/jiffies.h>
#include <linux/version.h>

#include "driver_common.h"
#include "hw_regs.h"

/* Bits estándar de 7 segmentos: bit0=A .. bit6=G */
#define SEG_A  (1U << 0)
#define SEG_B  (1U << 1)
#define SEG_C  (1U << 2)
#define SEG_D  (1U << 3)
#define SEG_E  (1U << 4)
#define SEG_F  (1U << 5)
#define SEG_G  (1U << 6)

#define CHAR_A      10
#define CHAR_BLANK  11

/* Periodo por paso del barrido: 2 ms x 8 estados = 16 ms (~62.5 Hz) */
#define LCD_REFRESH_MS  2

static const uint8_t mapa_7seg[] = {
    [0]          = SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F,         /* '0' */
    [1]          = SEG_B | SEG_C,                                         /* '1' */
    [2]          = SEG_A | SEG_B | SEG_D | SEG_E | SEG_G,                 /* '2' */
    [3]          = SEG_A | SEG_B | SEG_C | SEG_D | SEG_G,                 /* '3' */
    [4]          = SEG_B | SEG_C | SEG_F | SEG_G,                         /* '4' */
    [5]          = SEG_A | SEG_C | SEG_D | SEG_F | SEG_G,                 /* '5' */
    [6]          = SEG_A | SEG_C | SEG_D | SEG_E | SEG_F | SEG_G,         /* '6' */
    [7]          = SEG_A | SEG_B | SEG_C,                                 /* '7' */
    [8]          = SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F | SEG_G, /* '8' */
    [9]          = SEG_A | SEG_B | SEG_C | SEG_D | SEG_F | SEG_G,         /* '9' */
    [CHAR_A]     = SEG_A | SEG_B | SEG_C | SEG_E | SEG_F | SEG_G,         /* 'A' */
    [CHAR_BLANK] = 0x00                                                   /* OFF */
};

static const uint32_t com_bits[4] = {
    LCD_COM1_BIT,
    LCD_COM2_BIT,
    LCD_COM3_BIT,
    LCD_COM4_BIT
};

/*
 * Traduce los segmentos activos de los 3 dígitos a la máscara de pines GPIO2
 * correspondiente al COM actual, según la tabla de pines del display del TP.
 */
static uint32_t calcular_mascara_segmentos(uint8_t com_idx, uint8_t s1, uint8_t s2, uint8_t s3)
{
    uint32_t mask = 0;

    switch (com_idx) {
    case 0: /* COM1 (Pin 10): 3D(P2), 2D(P4), 1D(P6) */
        if (s3 & SEG_D) mask |= LCD_PIN2_BIT;
        if (s2 & SEG_D) mask |= LCD_PIN4_BIT;
        if (s1 & SEG_D) mask |= LCD_PIN6_BIT;
        break;

    case 1: /* COM2 (Pin 9): 3C(P1), 3E(P2), 2C(P3), 2E(P4), 1C(P5), 1E(P6) */
        if (s3 & SEG_C) mask |= LCD_PIN1_BIT;
        if (s3 & SEG_E) mask |= LCD_PIN2_BIT;
        if (s2 & SEG_C) mask |= LCD_PIN3_BIT;
        if (s2 & SEG_E) mask |= LCD_PIN4_BIT;
        if (s1 & SEG_C) mask |= LCD_PIN5_BIT;
        if (s1 & SEG_E) mask |= LCD_PIN6_BIT;
        break;

    case 2: /* COM3 (Pin 8): 3B(P1), 3G(P2), 2B(P3), 2G(P4), 1B(P5), 1G(P6) */
        if (s3 & SEG_B) mask |= LCD_PIN1_BIT;
        if (s3 & SEG_G) mask |= LCD_PIN2_BIT;
        if (s2 & SEG_B) mask |= LCD_PIN3_BIT;
        if (s2 & SEG_G) mask |= LCD_PIN4_BIT;
        if (s1 & SEG_B) mask |= LCD_PIN5_BIT;
        if (s1 & SEG_G) mask |= LCD_PIN6_BIT;
        break;

    case 3: /* COM4 (Pin 7): 3A(P1), 3F(P2), 2A(P3), 2F(P4), 1A(P5), 1F(P6) */
        if (s3 & SEG_A) mask |= LCD_PIN1_BIT;
        if (s3 & SEG_F) mask |= LCD_PIN2_BIT;
        if (s2 & SEG_A) mask |= LCD_PIN3_BIT;
        if (s2 & SEG_F) mask |= LCD_PIN4_BIT;
        if (s1 & SEG_A) mask |= LCD_PIN5_BIT;
        if (s1 & SEG_F) mask |= LCD_PIN6_BIT;
        break;
    }

    return mask;
}

/*
 * Ya que el display no cuenta con controlador ni memoria internar, el driver debe refrescarlo
 * Constantemente cada 2 ms utilizando esta función.
*/
static void lcd_timer_callback(struct timer_list *t)
{
    unsigned long flags;
    uint8_t s1, s2, s3;
    uint8_t com_idx, fase;
    uint32_t com_bit, seg_on, seg_off;
    uint32_t mask_set, mask_clr, reg_oe;

    /* 1. Leer dígitos y avanzar estado de forma segura */
    s1 = mapa_7seg[Host_Controller.lcd_digitos[0]];
    s2 = mapa_7seg[Host_Controller.lcd_digitos[1]];
    s3 = mapa_7seg[Host_Controller.lcd_digitos[2]];

    com_idx = (Host_Controller.lcd_estado >> 1) & 0x03; // bits superiores 0..3 -> COM1..COM4 
    fase    = Host_Controller.lcd_estado & 0x01; // LSB -> polaridad AC - 0: COM=3V3 , 1: COM=0V
    Host_Controller.lcd_estado = (Host_Controller.lcd_estado + 1) & 0x07; //contador y cuando llega a 111 resetea.

    /* 2. Traducir los segmentos a bits físicos de GPIO2 */
    com_bit = com_bits[com_idx]; // busco la máscara de bit en GPIO que corresponde al pin físico del COM
    seg_on  = calcular_mascara_segmentos(com_idx, s1, s2, s3); // devuelve un 1 en los pines de GPIO cuyos segmentos deben encenderse
    seg_off = LCD_SEG_MASK & ~seg_on; // calcula que pines de segmentos deben quedar apagados

    /* 3. Poner los 4 COM en Hi-Z antes de cambiar niveles para evitar glitches */
    reg_oe = ioread32(Host_Controller.pointer_mem + GPIO_OE); // Leo el Registro OE
    reg_oe |= LCD_COM_MASK; // pongo los 4 pines COM como entrada (Alta impedancia)
    reg_oe &= ~LCD_SEG_MASK; // pongo los 6 segmentos como salida
    iowrite32(reg_oe, Host_Controller.pointer_mem + GPIO_OE); // escribo en el Registro OE

    /* 4. Calcular niveles según la fase de polaridad alterna 
    Un segmento de LCD funciona por diferencia de tensión respecto a su COM:

    - Si tiene 3.3 V de diferencia (+3.3 V o -3.3 V), el cristal líquido se oscurece (ON).
    - Si tiene 0 V de diferencia, queda transparente (OFF).
    
    */

    if (fase == 0) { // Fase 0: COM activo a 3V3, segmentos ON a 0V
        mask_set = com_bit | seg_off;
        mask_clr = seg_on;
    } else { // Fase 1: COM activo a 0V, segmentos ON a 3V3
        mask_set = seg_on;
        mask_clr = com_bit | seg_off;
    }

    // Escribo en los registros de set y clear
    if (mask_clr)
        iowrite32(mask_clr, Host_Controller.pointer_mem + GPIO_CLEARDATAOUT);
    if (mask_set)
        iowrite32(mask_set, Host_Controller.pointer_mem + GPIO_SETDATAOUT);

    /* 5. Habilitar únicamente el COM actual como salida (0 en GPIO_OE) */
    reg_oe &= ~com_bit;
    iowrite32(reg_oe, Host_Controller.pointer_mem + GPIO_OE);

    /* 6. Reprogramar el timer de barrido */
    // Ya que los timer son one shot, lo pongo a correr de nuevo
    mod_timer(&Host_Controller.lcd_timer, jiffies + msecs_to_jiffies(LCD_REFRESH_MS));
}

/*
 * Decodifica el formato sugerido por la guía: dato = valor + 1000 * modo
 *   - modo = 0 (0..999):     muestra 000..999 (RPM)
 *   - modo = 1 (1000..1999): muestra A00..A99 (accesos de clientes)
 */
void lcd_actualizar_valor(uint16_t dato_codificado)
{
    unsigned long flags;
    uint8_t d1, d2, d3;
    uint16_t val;

    if (dato_codificado >= 1000) {
        val = (dato_codificado - 1000) % 100;
        d1  = CHAR_A;
        d2  = (val / 10) % 10;
        d3  = val % 10;
    } else {
        val = dato_codificado;
        d1  = (val / 100) % 10;
        d2  = (val / 10) % 10;
        d3  = val % 10;
    }

    Host_Controller.lcd_digitos[0] = d1;
    Host_Controller.lcd_digitos[1] = d2;
    Host_Controller.lcd_digitos[2] = d3;
}

int lcd_init(void)
{
    uint32_t reg_oe;

    Host_Controller.lcd_digitos[0] = 0;
    Host_Controller.lcd_digitos[1] = 0;
    Host_Controller.lcd_digitos[2] = 0;
    Host_Controller.lcd_estado     = 0;

    /* Segmentos como salida (0), comunes inicialmente en entrada/Hi-Z (1) */
    reg_oe = ioread32(Host_Controller.pointer_mem + GPIO_OE);
    reg_oe &= ~LCD_SEG_MASK;
    reg_oe |= LCD_COM_MASK;
    iowrite32(reg_oe, Host_Controller.pointer_mem + GPIO_OE);

    /* Arrancar con todos los pines del LCD en 0 */
    iowrite32(LCD_ALL_MASK, Host_Controller.pointer_mem + GPIO_CLEARDATAOUT);

    timer_setup(&Host_Controller.lcd_timer, lcd_timer_callback, 0);
    mod_timer(&Host_Controller.lcd_timer, jiffies + msecs_to_jiffies(LCD_REFRESH_MS));

    printk(KERN_INFO "[DRIVER] Display LCD inicializado\n");
    return 0;
}

void lcd_exit(void)
{
    uint32_t reg_oe;

    /* Detener el timer antes de apagar los pines */
    //del_timer_sync(&Host_Controller.lcd_timer);
    #if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 2, 0)
        timer_delete_sync(&Host_Controller.lcd_timer);
    #else
        del_timer_sync(&Host_Controller.lcd_timer);
    #endif

    /* Dejar todos los pines del LCD en 0 y en alta impedancia */
    iowrite32(LCD_ALL_MASK, Host_Controller.pointer_mem + GPIO_CLEARDATAOUT);
    reg_oe = ioread32(Host_Controller.pointer_mem + GPIO_OE);
    reg_oe |= LCD_ALL_MASK;
    iowrite32(reg_oe, Host_Controller.pointer_mem + GPIO_OE);

    printk(KERN_INFO "[DRIVER] Display LCD detenido\n");
}
