#include <gui/screen1_screen/Screen1View.hpp>
#include <gui/screen1_screen/Screen1Presenter.hpp>

Screen1Presenter::Screen1Presenter(Screen1View& v)
    : view(v)
{

}

void Screen1Presenter::activate()
{

}

void Screen1Presenter::deactivate()
{

}

void Screen1Presenter::notifyBoxPosition(int16_t x, int16_t y)
{
    view.updateBoxPosition(x, y);
}

void Screen1Presenter::notifyButtonState(bool pressed, uint32_t pressCount)
{
    view.updateButtonState(pressed, pressCount);
}

void Screen1Presenter::notifyUptime(uint32_t seconds)
{
    view.updateUptime(seconds);
}

void Screen1Presenter::notifyDtsTemperature(uint16_t rawCount)
{
    view.updateDtsTemperature(rawCount);
}
