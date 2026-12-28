#ifndef SCREEN1VIEW_HPP
#define SCREEN1VIEW_HPP

#include <gui_generated/screen1_screen/Screen1ViewBase.hpp>
#include <gui/screen1_screen/Screen1Presenter.hpp>

class Screen1View : public Screen1ViewBase
{
public:
    Screen1View();
    virtual ~Screen1View() {}
    virtual void setupScreen();
    virtual void tearDownScreen();

    /* MVP demo: called by Screen1Presenter when Model::tick() fires. */
    void updateBoxPosition(int16_t x, int16_t y);
    void updateButtonState(bool pressed, uint32_t pressCount);
    void updateUptime(uint32_t seconds);
    void updateDtsTemperature(uint16_t rawCount);

protected:
};

#endif // SCREEN1VIEW_HPP
