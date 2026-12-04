#include <linux/interrupt.h>
#include <linux/io.h>


#include "hw_regs.h"
#include "driver_common.h"

/* =========================================================
 * Rutina de atención de interrupción (ISR)
 * ========================================================= */
irqreturn_t Mi_handler_interrupt(int irq, void *dev_id)
{
    uint32_t irq_status;

    /* 1. Leo el registro de estado de interrupciones de GPIO2 */
    irq_status = ioread32(Host_Controller.pointer_mem + GPIO_IRQSTATUS_0);

    /* 2. Verifico si la interrupción la disparó realmente el pin 12 */
    if (!(irq_status & (1 << MI_PIN_GPIO)))
        return IRQ_NONE;

    /* 3. Limpio el flag de interrupción */
    iowrite32((1 << MI_PIN_GPIO), Host_Controller.pointer_mem + GPIO_IRQSTATUS_0);

    /* 4. Registro el evento del tacómetro */
    Host_Controller.pulsos++;

    return IRQ_HANDLED;
}