/* --- Listing 1 --- */
void DashboardScreenView::updateAdcValue(uint16_t raw, uint16_t mv)
{
    /* Update text as before */
    Unicode::snprintf(adcValueTextBuffer,
    ADCVALUETEXT_SIZE, "
    %d.%02d V"
    , mv/1000, (mv%1000)/10);
    adcValueText.invalidate();
    /* Add to scrolling graph */
    adcGraphDataSeries.addDataPoint((int16_t)raw);
}
