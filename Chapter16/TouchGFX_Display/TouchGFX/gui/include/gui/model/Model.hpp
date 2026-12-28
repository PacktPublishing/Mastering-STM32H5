#ifndef MODEL_HPP
#define MODEL_HPP

#include <stdint.h>

class ModelListener;

class Model
{
public:
    Model();

    void bind(ModelListener* listener)
    {
        modelListener = listener;
    }

    void tick();

protected:
    ModelListener* modelListener;

    /* Demo state — chip-B-only peripherals so the dashboard MVP wiring
     * is provable on a single board. The full Chapter 15 dashboard
     * substitutes Chapter 15 ThreadX-queue reads in tick() — but with the
     * Riverdi shield seated, the Arduino-Zio header is fully consumed,
     * so external Chapter 15 sensors live on a separate board reachable
     * over Ethernet/USB. */
    uint32_t lastUptimeSec;
    uint32_t buttonPressCount;
    bool     buttonPrev;
    uint16_t demoPhase;          /* 0..359, animates box position */
    bool     dtsInitialised;
    uint16_t lastDtsCount;
};

#endif // MODEL_HPP
