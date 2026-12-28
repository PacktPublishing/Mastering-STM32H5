/* --- Listing 1 --- */
/* Add to monitor_entry’s print section */
TX_THREAD *threads[] = {
    &heartbeat_tcb, &monitor_tcb, &adc_tcb, &dac_tcb, &uart_tcb, &can_tcb, &eth_tcb, &wdg_tcb
};
const char *names[] = { "Heartbeat", "Monitor", "ADC", "SAI DAC", "UART", "CAN", "Ethernet", "Watchdog" };
printf("Thread stack usage:\r\n");
for (int i = 0; i < 8; i++)
{
    tx_thread_stack_analyze(threads[i]);
    ULONG used = threads[i]->tx_thread_stack_size - (ULONG)threads[i]->tx_thread_stack_ptr
    + (ULONG)threads[i]->tx_thread_stack_start;
    printf(" %-10s: %4lu/%4lu bytes ",
    names[i], used, threads[i]->tx_thread_stack_size);
}
Stack sizing rule: If any thread’s High Water Mark (HWM –- the deepest the stack was ever used) is within 20% of the total stack size, increase that stack. A ThreadX stack overflow is a hard fault with no informative message.
}
