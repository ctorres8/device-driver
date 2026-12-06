#ifndef HW_REGS_H
#define HW_REGS_H

/* =========================================================
 * Direcciones físicas base y tamaños (AM335x)
 * ========================================================= */

#define CM_PER                              0x44E00000  // Clock Module Peripheral
#define CM_PER_SIZE                         0x400       // 1 kB

#define GPIO2                               0x481AC000  // General Purpose I/O 2
#define GPIO2_SIZE                          0x1000      // 4 kB

/* =========================================================
 * Offsets y máscaras del Clock Module (CM_PER)
 * ========================================================= */

#define CM_PER_GPIO2_CLKCTRL                0xB0
#define OFFSET_CLOCK_GPIO2                  CM_PER_GPIO2_CLKCTRL
#define CM_PER_GPIO2_CLKCTRL_MODULEMODE_EN  0x02
#define CM_PER_GPIO2_CLKCTRL_OPTCLK_EN      (1 << 18)

/* =========================================================
 * Offsets de registros de GPIO2
 * ========================================================= */

// Estado y dirección

#define GPIO_SYSSTATUS                      0x114
#define GPIO_OE                             0x134

// Debouncing

#define GPIO_DEBOUNCENABLE                  0x150
#define GPIO_DEBOUNCINGTIME                 0x154
#define DEBOUNCETIME                        0x05        // (DEBOUNCETIME + 1) * 31 us

// Interrupciones
#define GPIO_IRQSTATUS_0                    0x2C
#define GPIO_IRQSTATUS_1                    0x30
#define GPIO_IRQSTATUS_SET_0                0x34
#define GPIO_IRQSTATUS_SET_1                0x38
#define GPIO_IRQSTATUS_CLR_0                0x3C
#define GPIO_IRQSTATUS_CLR_1                0x40

// Detección de nivel y flanco
#define GPIO_LEVELDETECT_0                  0x140
#define GPIO_LEVELDETECT_1                  0x144
#define GPIO_RISINGDETECT                   0x148
#define GPIO_FALLINGDETECT                  0x14C


// Lectura y escritura de datos
#define GPIO_DATAIN                         0x138
#define GPIO_DATAOUT                        0x13C
#define GPIO_CLEARDATAOUT                   0x190
#define GPIO_SETDATAOUT                     0x194

/* =========================================================
 * Pines dedicados
 * ========================================================= */
#define MI_PIN_GPIO                         12          // Entrada del fotodiodo (GPIO2_12)

/* Mapeo sugerido en GPIO2 (evitando GPIO2_12 del tacómetro) */
#define LCD_PIN1_BIT   (1U << 6)   /* 3C, 3B, 3A */
#define LCD_PIN2_BIT   (1U << 7)   /* 3D, 3E, 3G, 3F */
#define LCD_PIN3_BIT   (1U << 8)   /* 2C, 2B, 2A */
#define LCD_PIN4_BIT   (1U << 9)   /* 2D, 2E, 2G, 2F */
#define LCD_PIN5_BIT   (1U << 10)  /* 1C, 1B, 1A */
#define LCD_PIN6_BIT   (1U << 11)  /* 1D, 1E, 1G, 1F */

#define LCD_COM4_BIT   (1U << 13)  /* Pin 7  del LCD */
#define LCD_COM3_BIT   (1U << 14)  /* Pin 8  del LCD */
#define LCD_COM2_BIT   (1U << 15)  /* Pin 9  del LCD */
#define LCD_COM1_BIT   (1U << 16)  /* Pin 10 del LCD */

#define LCD_SEG_MASK   (LCD_PIN1_BIT | LCD_PIN2_BIT | LCD_PIN3_BIT | LCD_PIN4_BIT | LCD_PIN5_BIT | LCD_PIN6_BIT)
#define LCD_COM_MASK   (LCD_COM1_BIT | LCD_COM2_BIT | LCD_COM3_BIT | LCD_COM4_BIT)
#define LCD_ALL_MASK   (LCD_SEG_MASK | LCD_COM_MASK)

#endif /* HW_REGS_H */
