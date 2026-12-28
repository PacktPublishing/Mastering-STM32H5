/* --- Listing 1 --- */
/* SystemData.h — shared between ThreadX C threads and TouchGFX C++ Model */
#ifndef SYSTEM_DATA_H
#define SYSTEM_DATA_H
#ifdef __cplusplus
extern "C" {
#endif
#include "tx_api.h"
#include <stdint.h>
    /* GUI-facing data snapshot — updated by Model::tick() from ThreadX queues */
    typedef struct {
        uint16_t adc_raw; /* Latest ADC reading, 0-4095 */
        uint16_t adc_mv; /* Millivolts */
        uint8_t eth_link_up; /* 1 = link up, 0 = link down */
        uint32_t can_frame_count; /* Total CAN frames received */
        uint32_t uptime_seconds; /* System uptime in seconds */
    } SystemSnapshot_t;
    /* Queues written by ThreadX threads, read by TouchGFX Model::tick() */
    extern TX_QUEUE gui_adc_queue; /* adc_msg_t messages from ADC thread */
    extern TX_QUEUE gui_can_queue; /* can_frame_t messages from CAN thread */
    extern uint8_t gui_eth_link; /* Updated by ETH thread — single byte */
    extern uint32_t gui_uptime_sec; /* Updated by Monitor thread */
#ifdef __cplusplus
}
#endif
#endif /* SYSTEM_DATA_H */

/* --- Listing 2 --- */
class ModelListener {
    public:
    ModelListener() : model(0) {}
    virtual ~ModelListener() {}
    void bind(Model* m) { model = m; }
    /* Called by Model when new data is available */
    virtual void notifyAdcUpdate(uint16_t raw, uint16_t mv) {}
    virtual void notifyEthUpdate(bool linkUp) {}
    virtual void notifyCanUpdate(uint32_t frameCount) {}
    virtual void notifyUptimeUpdate(uint32_t seconds) {}
    protected:
    Model* model;
};

/* --- Listing 3 --- */
#include "Model.hpp"
#include "SystemData.h"

Model::Model() : modelListener(0), lastEthLink(0), canFrameCount(0) {}

void Model::tick()
{
    /* ADC: drain queue, keep the latest value */
    adc_msg_t adc_msg;
    bool got_adc = false;
    while (tx_queue_receive(&gui_adc_queue, &adc_msg, TX_NO_WAIT) == TX_SUCCESS)
        got_adc = true;
    if (got_adc && modelListener)
        modelListener->notifyAdcUpdate(adc_msg.raw, adc_msg.mv);

    /* CAN: count all received frames */
    can_frame_t can_msg;
    bool got_can = false;
    while (tx_queue_receive(&gui_can_queue, &can_msg, TX_NO_WAIT) == TX_SUCCESS) {
        canFrameCount++;
        got_can = true;
    }
    if (got_can && modelListener)
        modelListener->notifyCanUpdate(canFrameCount);

    /* Ethernet: check link state change */
    uint8_t eth = gui_eth_link;
    if (eth != lastEthLink) {
        lastEthLink = eth;
        if (modelListener)
            modelListener->notifyEthUpdate(eth != 0);
    }

    /* Uptime: check every ~60 ticks (approx 1 second at 60 Hz) */
    static uint16_t tick_count = 0;
    if (++tick_count >= 60) {
        tick_count = 0;
        if (modelListener)
            modelListener->notifyUptimeUpdate(gui_uptime_sec);
    }
}

/* --- Listing 4 --- */
#include <gui/dashboard_screen/DashboardScreenView.hpp>
#include <gui/dashboard_screen/DashboardScreenPresenter.hpp>

DashboardScreenPresenter::DashboardScreenPresenter(DashboardScreenView& v) : view(v) {}
void DashboardScreenPresenter::activate()   {}
void DashboardScreenPresenter::deactivate() {}

/* Forward Model events to View */
void DashboardScreenPresenter::notifyAdcUpdate(uint16_t raw, uint16_t mv)
{
    view.updateAdcValue(raw, mv);
}
void DashboardScreenPresenter::notifyEthUpdate(bool linkUp)
{
    view.updateEthStatus(linkUp);
}
void DashboardScreenPresenter::notifyCanUpdate(uint32_t count)
{
    view.updateCanCount(count);
}
void DashboardScreenPresenter::notifyUptimeUpdate(uint32_t secs)
{
    view.updateUptime(secs);
}

/* --- Listing 5 --- */
#include <gui/dashboard_screen/DashboardScreenView.hpp>
#include <texts/TextKeysAndLanguages.hpp>
#include <touchgfx/Unicode.hpp>
#include <stdio.h>

DashboardScreenView::DashboardScreenView() {}
void DashboardScreenView::setupScreen()    {}
void DashboardScreenView::tearDownScreen() {}

void DashboardScreenView::updateAdcValue(uint16_t raw, uint16_t mv)
{
    Unicode::snprintf(adcValueTextBuffer, ADCVALUETEXT_SIZE,
                      "%d.%02d V", mv / 1000, (mv % 1000) / 10);
    adcValueText.invalidate();
}

void DashboardScreenView::updateEthStatus(bool linkUp)
{
    Unicode::snprintf(ethStatusTextBuffer, ETHSTATUSTEXT_SIZE,
                      linkUp ? "UP" : "DOWN");
    ethStatusText.invalidate();
    ethLedBox.setColor(linkUp
                       ? touchgfx::Color::getColorFromRGB(0,   255, 0)
                       : touchgfx::Color::getColorFromRGB(128, 0,   0));
    ethLedBox.invalidate();
}

void DashboardScreenView::updateCanCount(uint32_t count)
{
    Unicode::snprintf(canCountTextBuffer, CANCOUNTTEXT_SIZE, "%u", count);
    canCountText.invalidate();
}

void DashboardScreenView::updateUptime(uint32_t secs)
{
    uint32_t h = secs / 3600;
    uint32_t m = (secs % 3600) / 60;
    uint32_t s = secs % 60;
    Unicode::snprintf(uptimeTextBuffer, UPTIMETEXT_SIZE,
                      "%02u:%02u:%02u", h, m, s);
    uptimeText.invalidate();
}

/* Screen transition callbacks */
void DashboardScreenView::buttonSettingsClickedHandler()
{
    application().gotoSettingsScreenNoTransition();
}
