#include <gui/screen1_screen/Screen1View.hpp>
#include <touchgfx/Color.hpp>

Screen1View::Screen1View()
{

}

void Screen1View::setupScreen()
{
    Screen1ViewBase::setupScreen();
}

void Screen1View::tearDownScreen()
{
    Screen1ViewBase::tearDownScreen();
}

/* Move the box to (x, y), invalidating both the old and new locations so
 * the engine repaints the affected pixels and the box appears to slide. */
void Screen1View::updateBoxPosition(int16_t x, int16_t y)
{
    box1.invalidate();      /* mark previous bounds dirty */
    box1.moveTo(x, y);
    box1.invalidate();      /* mark new bounds dirty */
}

/* Flip the box colour while the USER button is held, white otherwise.
 * Demonstrates an interactive data path from physical input through
 * Model -> Presenter -> View. */
void Screen1View::updateButtonState(bool pressed, uint32_t pressCount)
{
    (void)pressCount;
    box1.setColor(pressed
                  ? touchgfx::Color::getColorFromRGB(0,   200, 80)    /* green when held */
                  : touchgfx::Color::getColorFromRGB(255, 255, 255)); /* white otherwise */
    box1.invalidate();
}

/* Hook for a TextArea-driven Uptime widget. With the current single-Box
 * UI we leave it stubbed; once the customer adds an `uptimeText`
 * TextArea in TouchGFX Designer they replace this body with
 *     Unicode::snprintf(uptimeTextBuffer, ..., "%02u:%02u", ...);
 *     uptimeText.invalidate();
 * and the rest of the wiring stays unchanged. */
void Screen1View::updateUptime(uint32_t seconds)
{
    (void)seconds;
}

/* DTS temperature → box colour. The H5 DTS reports a count proportional
 * to silicon temperature; warmer chips read higher counts. We map the
 * count linearly to the red↔blue band: typical ~3500-4500 at room
 * temperature on this board. The button-pressed state takes priority
 * (handled in updateButtonState) — when released, this colour applies. */
void Screen1View::updateDtsTemperature(uint16_t rawCount)
{
    /* Map: cold ~ 3000 → blue (0,80,255); hot ~ 5500 → red (255,80,0).
     * Outside that range the channels saturate. */
    int32_t span = 2500;          /* cold..hot count range */
    int32_t cold = 3000;
    int32_t pos  = (int32_t)rawCount - cold;
    if (pos < 0)        pos = 0;
    if (pos > span)     pos = span;

    uint8_t r = (uint8_t)((pos        * 255) / span);
    uint8_t b = (uint8_t)(((span - pos) * 255) / span);
    uint8_t g = 80;               /* fixed mid-green so changes stay visible */

    box1.setColor(touchgfx::Color::getColorFromRGB(r, g, b));
    box1.invalidate();
}
