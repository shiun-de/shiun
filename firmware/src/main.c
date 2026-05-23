/*
 * main.c — Shiun boot entry. About 30 lines, by design.
 */
#include "system.h"
#include "power.h"
#include "rtc.h"
#include "i2c.h"
#include "veml7700.h"
#include "display.h"
#include "exti.h"
#include "scheduler.h"

int main(void)
{
    /* system_init() is called from Reset_Handler before main(), so we
     * don't repeat it here — it'd just be a NOP on warm calls. */

    power_init();
    rtc_init();
    i2c_init();
    veml7700_init();
    display_init();
    display_blank();

    /* EXTI3 ← VEML7700 INT, falling edge. Port B (PB3). */
    exti_configure_falling(3, 1);

    scheduler_run();
    /* unreachable */
    return 0;
}
