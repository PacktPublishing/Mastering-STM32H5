/* --- Listing 1 --- */
/* Commands from GUI -> ThreadX threads */
typedef enum {
    GUI_CMD_NONE           = 0,
    GUI_CMD_LED_GREEN_ON   = 1,
    GUI_CMD_LED_GREEN_OFF  = 2,
    GUI_CMD_LED_YELLOW_ON  = 3,
    GUI_CMD_LED_YELLOW_OFF = 4,
} GuiCommand_t;

/* Single-slot queue: GUI posts commands, executor thread runs them */
extern TX_QUEUE gui_command_queue;

/* --- Listing 2 --- */
void SettingsScreenPresenter::notifyGreenLedToggled(bool on)
{
    GuiCommand_t cmd = on ? GUI_CMD_LED_GREEN_ON : GUI_CMD_LED_GREEN_OFF;
    ULONG msg = (ULONG)cmd;
    tx_queue_send(&gui_command_queue, &msg, TX_NO_WAIT);
}

void SettingsScreenPresenter::notifyYellowLedToggled(bool on)
{
    GuiCommand_t cmd = on ? GUI_CMD_LED_YELLOW_ON : GUI_CMD_LED_YELLOW_OFF;
    ULONG msg = (ULONG)cmd;
    tx_queue_send(&gui_command_queue, &msg, TX_NO_WAIT);
}

void SettingsScreenPresenter::notifyAdcIntervalChanged(uint32_t ms)
{
    /* Store in Model for persistence across screen transitions */
    model->setAdcInterval(ms);
}

/* --- Listing 3 --- */
void SettingsScreenView::greenLedToggledHandler()
{
    presenter->notifyGreenLedToggled(greenLedToggle.getState());
}

void SettingsScreenView::yellowLedToggledHandler()
{
    presenter->notifyYellowLedToggled(yellowLedToggle.getState());
}

void SettingsScreenView::adcIntervalUpHandler()
{
    if (adcInterval < 2000) adcInterval += 100;
    Unicode::snprintf(intervalValueTextBuffer, INTERVALVALUETEXT_SIZE,
                      "%u ms", adcInterval);
    intervalValueText.invalidate();
    presenter->notifyAdcIntervalChanged(adcInterval);
}

void SettingsScreenView::adcIntervalDownHandler()
{
    if (adcInterval > 100) adcInterval -= 100;
    Unicode::snprintf(intervalValueTextBuffer, INTERVALVALUETEXT_SIZE,
                      "%u ms", adcInterval);
    intervalValueText.invalidate();
    presenter->notifyAdcIntervalChanged(adcInterval);
}

void SettingsScreenView::buttonBackClickedHandler()
{
    application().gotoDashboardScreenNoTransition();
}

/* --- Listing 4 --- */
static TX_THREAD gui_cmd_tcb;
static UCHAR     gui_cmd_stack[512];

static VOID gui_cmd_entry(ULONG arg)
{
    (void)arg;
    while (1) {
        ULONG msg;
        tx_queue_receive(&gui_command_queue, &msg, TX_WAIT_FOREVER);
        switch ((GuiCommand_t)msg) {
            case GUI_CMD_LED_GREEN_ON:
                HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);
                break;
            case GUI_CMD_LED_GREEN_OFF:
                HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET);
                break;
            case GUI_CMD_LED_YELLOW_ON:
                HAL_GPIO_WritePin(GPIOF, GPIO_PIN_4, GPIO_PIN_SET);
                break;
            case GUI_CMD_LED_YELLOW_OFF:
                HAL_GPIO_WritePin(GPIOF, GPIO_PIN_4, GPIO_PIN_RESET);
                break;
            default:
                break;
        }
    }
}

/* In App_ThreadX_Init: */
tx_thread_create(&gui_cmd_tcb, "GUI Cmd", gui_cmd_entry, 0,
                 gui_cmd_stack, sizeof(gui_cmd_stack),
                 13, 13, TX_NO_TIME_SLICE, TX_AUTO_START);

/* --- Listing 5 --- */
/* In SystemData.h */
extern volatile uint32_t gui_adc_interval_ms;   /* default 100 */

/* In Model::setAdcInterval() */
void Model::setAdcInterval(uint32_t ms)
{
    gui_adc_interval_ms = ms;
}

/* In the ADC Sampler thread entry function */
static VOID adc_entry(ULONG arg)
{
    (void)arg;
    while (1) {
        tx_thread_sleep(gui_adc_interval_ms);   /* Variable sleep */
        /* ... ADC conversion ... */
    }
}
