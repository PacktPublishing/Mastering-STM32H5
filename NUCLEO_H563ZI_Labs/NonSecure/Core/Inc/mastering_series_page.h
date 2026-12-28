/* mastering_series_page.h — slim HTML5 landing page for the Embedded Mastery
 * Series, served by the board's HTTP server. Vendored as a header rather than
 * typed-out-in-the-book because it would be a horrible transcription exercise
 * (~3.4 KB of escaped C string literals).
 *
 * Companion to: vol1.md S12.x — TCP/HTTP server lab.
 * Live version: https://www.angrypixieelectronics.com/mastering-series
 *
 * Drop this file into Core/Inc/ in the cumulative project, then in
 * app_netxduo.c replace `demo_page` with `mastering_series_page` in the
 * HTTP server thread.
 *
 * Memory: lives in flash as `static const`, no RAM cost.
 */
#ifndef MASTERING_SERIES_PAGE_H
#define MASTERING_SERIES_PAGE_H

static const char mastering_series_page[] =
"<!DOCTYPE html>\r\n"
"<html lang=\"en\"><head><meta charset=\"utf-8\">"
"<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
"<title>Embedded Mastery Series \xe2\x80\x94 served from a NUCLEO-H563ZI</title>"
"<style>"
"body{font:16px/1.55 system-ui,sans-serif;max-width:780px;margin:0 auto;padding:1.5em;color:#1a1a1a;background:#faf9f5}"
"h1{font-size:1.9em;margin:0 0 .2em;line-height:1.15}"
"p.kicker{text-transform:uppercase;letter-spacing:.14em;font-size:.78em;opacity:.7;margin:0 0 .6em}"
"p.lead{font-size:1.08em;opacity:.88;margin:0 0 1.4em;max-width:640px}"
"h2{font-size:1.25em;margin:1.6em 0 .6em;border-bottom:2px solid #1a1a1a;padding-bottom:.2em}"
".vol{display:flex;align-items:baseline;gap:.7em;padding:.4em 0;border-bottom:1px solid #e3e0d3}"
".vol .n{font-weight:700;color:#c63;font-family:Consolas,monospace;min-width:2.2em}"
".vol .t{font-weight:600}"
".vol .b{opacity:.7;font-size:.92em;margin-left:.4em}"
"footer{margin-top:2em;padding-top:1em;border-top:1px solid #e3e0d3;font-size:.86em;opacity:.75}"
"a{color:#c63}"
"</style></head><body>"
"<p class=\"kicker\">Embedded Mastery Series</p>"
"<h1>Nine MCU families. One peripheral at a time.</h1>"
"<p class=\"lead\">Hands-on volumes that take you from board bring-up through "
"RTOS-orchestrated, network-connected, multi-peripheral systems on a specific chip. "
"Every lab is bench-verified end to end before publication.</p>"
"<p class=\"lead\"><strong>You are reading this from a NUCLEO-H563ZI</strong> running "
"the v2 cumulative project \xe2\x80\x94 ThreadX kernel, NetX Duo TCP stack, raw-socket HTTP "
"server. The board <em>is</em> the web server.</p>"
"<h2>Volumes</h2>"
"<div class=\"vol\"><span class=\"n\">V1</span><span class=\"t\">STM32H5</span><span class=\"b\">NUCLEO-H563ZI \xc2\xb7 Cortex-M33 \xc2\xb7 in progress</span></div>"
"<div class=\"vol\"><span class=\"n\">V2</span><span class=\"t\">STM32U5</span><span class=\"b\">NUCLEO-U5A5ZJ \xc2\xb7 Cortex-M33 ULP</span></div>"
"<div class=\"vol\"><span class=\"n\">V3</span><span class=\"t\">Nordic nRF54L15</span><span class=\"b\">BLE 6.0 + 802.15.4</span></div>"
"<div class=\"vol\"><span class=\"n\">V4</span><span class=\"t\">Espressif ESP32-S3</span><span class=\"b\">Xtensa LX7 \xc2\xb7 Wi-Fi + BLE</span></div>"
"<div class=\"vol\"><span class=\"n\">V5</span><span class=\"t\">STM32N6 \xe2\x80\x94 Edge AI</span><span class=\"b\">Cortex-M55 + Neural-ART NPU</span></div>"
"<div class=\"vol\"><span class=\"n\">V6</span><span class=\"t\">Espressif ESP32-C6</span><span class=\"b\">RISC-V \xc2\xb7 Wi-Fi 6 + Thread + Zigbee</span></div>"
"<div class=\"vol\"><span class=\"n\">V7</span><span class=\"t\">Microchip PIC32MZ-EF</span><span class=\"b\">MIPS M-Class + crypto</span></div>"
"<div class=\"vol\"><span class=\"n\">V8</span><span class=\"t\">STM32MP1</span><span class=\"b\">Cortex-A7 dual + Cortex-M4 \xc2\xb7 Linux + RTOS</span></div>"
"<div class=\"vol\"><span class=\"n\">V9</span><span class=\"t\">STM32WL \xe2\x80\x94 LoRa</span><span class=\"b\">Cortex-M4 + sub-GHz radio</span></div>"
"<h2>About</h2>"
"<p>Written by Paul Warmuth and published by Angry Pixie Electronics. Every lab "
"is verified on the actual hardware before publication \xe2\x80\x94 code listings on the "
"companion site are the same code that ran on the bench, with the same workarounds "
"for the same vendor bugs you'll hit when you try it yourself.</p>"
"<footer>Live at <a href=\"https://www.angrypixieelectronics.com/mastering-series\">angrypixieelectronics.com/mastering-series</a> \xc2\xb7 "
"Served from STM32H563ZI @ 250 MHz \xc2\xb7 NetX Duo 6.4.0 raw-socket HTTP/1.0</footer>"
"</body></html>\r\n";

#define MASTERING_SERIES_PAGE_LEN (sizeof(mastering_series_page) - 1)

#endif /* MASTERING_SERIES_PAGE_H */
