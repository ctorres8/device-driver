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

/* Espacio reservado para los pines del Display LCD cuando los definamos */

#endif /* HW_REGS_H */
