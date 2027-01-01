# JC3248W535 hardware

This firmware targets the Guition (Shenzhen Jingcai Intelligent) JC3248W535 ESP32-S3 board (JC3248W535, sold as a 3.5-inch touch display board). The following mapping is taken from the working firmware, not a claim about all manufacturing revisions. Confirm your PCB's model, display controller, flash and PSRAM before programming. The [manufacturer specification](https://www.guition.com/icms/upload/fb081940d6fc11f09850077a33e1404f/FTPData/UEditor/file/2026121/1768961095054/JC3248W535%20Specifications-EN.pdf) lists the ESP32-S3-WROOM-1 dual-core 240 MHz controller, 512 KB internal SRAM, 384 KB ROM, 8 MB PSRAM, 16 MB flash, capacitive touch, a card interface, and 5 V operating voltage. The currently supported board uses the wiring below; accessories/revisions may differ.

| Function | GPIO / bus |
| --- | --- |
| AXS15231B QSPI clock | 47 |
| QSPI data 0, 1, 2, 3 | 21, 48, 40, 39 |
| LCD CS | 45 |
| LCD reset / DC | No separate GPIO configured |
| QSPI protocol | SPI2, mode 3, 40 MHz |
| Touch SDA / SCL | 4 / 8 (400 kHz) |
| Backlight PWM | 1 (1 kHz) |
| I²S LRCLK / BCLK / DOUT | 2 / 42 / 41 |
| Display | 320×480 native RGB565, rotated 90° to landscape |
| Flash | 16 MB |
| PSRAM | Octal, 80 MHz |

Speaker requires the compatible board audio circuit and a speaker connected to its intended speaker connector. Do not connect a speaker directly to an ESP32 GPIO. Use the board's rated USB supply. An alternative PCB revision may need a different init sequence or pin mapping. The bundled driver uses Espressif's `esp_lcd_axs15231b` 2.0.2 with the board-specific register sequence. No external Ethernet or SD card features are currently configured.
