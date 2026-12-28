#include <gui/model/Model.hpp>
#include <gui/model/ModelListener.hpp>

extern "C" {
#include "main.h"
#include "stm32h5xx_hal.h"
#include "stm32h563xx.h"        /* DTS_TypeDef and DTS_NS macros */
}

#include <math.h>

/* DTS_CFGR1 bit layout (RM0481 §27): TS1_EN bit 0, TS1_START bit 4,
 * INTRIG_SEL[1:0] bits 13:12, REFCLK_SEL bit 17, HSREF_CLK_DIV[3:0] bits
 * 27:24, SMP_TIME[3:0] bits 31:28. We use software trigger + PCLK1
 * REFCLK + max sample window so the integrator counts long enough for
 * a stable reading at room temperature. */
#define DTS_CFGR1_TS1_EN          (1U <<  0)
#define DTS_CFGR1_TS1_START       (1U <<  4)
#define DTS_CFGR1_HSREF_DIV_1     (1U << 24)   /* lowest divider */
#define DTS_CFGR1_SMP_TIME_15     (15U << 28)  /* longest sample window */

#define DTS_SR_TS1_RDY            (1U << 15)
#define DTS_SR_TS_END             (1U <<  1)

static void dts_init_once(void)
{
    __HAL_RCC_DTS_CLK_ENABLE();
    /* Clear, then configure: enable TS1, max sample, divider 1, software
     * trigger (INTRIG_SEL = 0), PCLK1 as REFCLK (REFCLK_SEL = 0). */
    DTS_NS->CFGR1 = DTS_CFGR1_SMP_TIME_15 | DTS_CFGR1_HSREF_DIV_1 | DTS_CFGR1_TS1_EN;
    /* Wait for TS1_RDY — sensor warm-up after enable is ~40 µs. */
    uint32_t guard = 100000;
    while (((DTS_NS->SR & DTS_SR_TS1_RDY) == 0) && (--guard != 0)) { }
    /* Kick off the first measurement. Subsequent ticks re-trigger. */
    DTS_NS->CFGR1 |= DTS_CFGR1_TS1_START;
}

static uint16_t dts_read_count(void)
{
    /* Non-blocking: grab whatever's currently in DR, then re-arm.
     * DR.MEAS is bits 15:0 — the count of REFCLK pulses captured during
     * the SMP_TIME window. As silicon temperature rises, the on-die
     * sensor frequency rises, so the count increases. */
    uint16_t meas = (uint16_t)(DTS_NS->DR & 0xFFFFU);

    /* Clear end flag and re-trigger for the next sample. */
    DTS_NS->ICIFR = DTS_SR_TS_END;
    DTS_NS->CFGR1 |= DTS_CFGR1_TS1_START;
    return meas;
}

Model::Model()
    : modelListener(0),
      lastUptimeSec(0),
      buttonPressCount(0),
      buttonPrev(false),
      demoPhase(0),
      dtsInitialised(false),
      lastDtsCount(0)
{
}

void Model::tick()
{
    if (!modelListener) return;

    if (!dtsInitialised) {
        dts_init_once();
        dtsInitialised = true;
    }

    /* Animate box X/Y in a sine pattern so the user sees the MVP path is
     * alive at 60 Hz. Phase advances ~1° per frame → ~6 sec per cycle. */
    demoPhase = (demoPhase + 1) % 360;
    float radians = (float)demoPhase * 3.14159265f / 180.0f;
    int16_t x = (int16_t)(135.0f + 100.0f * sinf(radians));      /* 35..235 */
    int16_t y = (int16_t)(215.0f + 50.0f  * sinf(radians * 2));  /* 165..265 */
    modelListener->notifyBoxPosition(x, y);

    /* USER button (B1, PC13) on this carrier reads HIGH while held.
     * Detect a press transition and count it. Chapter 15 ThreadX queue
     * reads slot in here on a networked dashboard build. */
    bool pressed = (HAL_GPIO_ReadPin(BUTTON_USER_GPIO_Port, BUTTON_USER_Pin) == GPIO_PIN_SET);
    if (pressed && !buttonPrev) {
        buttonPressCount++;
    }
    if (pressed != buttonPrev) {
        modelListener->notifyButtonState(pressed, buttonPressCount);
    }
    buttonPrev = pressed;

    /* Uptime — once per wall-clock second from HAL_GetTick(). */
    uint32_t up = HAL_GetTick() / 1000;
    if (up != lastUptimeSec) {
        lastUptimeSec = up;
        modelListener->notifyUptime(up);
    }

    /* DTS — sample once per second alongside uptime, only notify on
     * meaningful change (>=8 counts) to avoid flooding the View with
     * minor jitter. The carrier's framebuffer can render the change
     * smoothly via the Box's setColor + invalidate. */
    if (up != lastUptimeSec - 1) {  /* (always fall through to keep simple) */ }
    static uint8_t dtsTickDivider = 0;
    if (++dtsTickDivider >= 30) {   /* ~0.5 s at 60 Hz */
        dtsTickDivider = 0;
        uint16_t count = dts_read_count();
        if (count != 0) {  /* first read may be 0 if sensor still warming */
            int delta = (int)count - (int)lastDtsCount;
            if (delta < 0) delta = -delta;
            if (delta >= 8 || lastDtsCount == 0) {
                lastDtsCount = count;
                modelListener->notifyDtsTemperature(count);
            }
        }
    }
}
