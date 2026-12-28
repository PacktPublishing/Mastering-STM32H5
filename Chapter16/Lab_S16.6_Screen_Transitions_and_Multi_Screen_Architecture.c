/* --- Listing 1 --- */
{
    /* Slide new screen in from the right */
    application().gotoCanDetailScreenSlideTransitionCustom(touchgfx::EAST);
}
/* In CanDetailScreenView: */
void CanDetailScreenView::buttonBackClickedHandler()
{
    /* Slide back to dashboard from the left */
    application().gotoDashboardScreenSlideTransitionCustom(touchgfx::WEST);
}
/* In Model.hpp: */
struct CanFrameRecord
{
    uint32_t id;
    uint8_t len;
    uint8_t data[8];
};
class Model
{
    public:
    /* ... existing ... */
    CanFrameRecord canHistory[10];
    uint8_t canHistoryCount;
    uint32_t canFrameTotal;
    /* In tick() when a CAN frame arrives: */
    /* Store in ring buffer */
    canHistory[canHistoryCount % 10] = new_frame;
    canHistoryCount++;
    canFrameTotal++;
};
