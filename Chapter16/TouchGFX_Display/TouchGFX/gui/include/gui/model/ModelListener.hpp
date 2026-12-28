#ifndef MODELLISTENER_HPP
#define MODELLISTENER_HPP

#include <gui/model/Model.hpp>
#include <stdint.h>

class ModelListener
{
public:
    ModelListener() : model(0) {}

    virtual ~ModelListener() {}

    void bind(Model* m)
    {
        model = m;
    }

    /* Notifications fired from Model::tick() — overridden by Presenters
     * that want to react. Default no-op so Presenters only override what
     * they care about. */
    virtual void notifyBoxPosition(int16_t x, int16_t y) {}
    virtual void notifyButtonState(bool pressed, uint32_t pressCount)  {}
    virtual void notifyUptime(uint32_t seconds)                       {}
    virtual void notifyDtsTemperature(uint16_t rawCount)              {}

protected:
    Model* model;
};

#endif // MODELLISTENER_HPP
