# Deki Heltec Boards

Build targets for Heltec boards. Install the package and the boards appear in the Build panel's target list; choosing one copies it into your project with a boot scene that brings the display, the buttons and the LoRa radio up.

| Target | Board | Display | Input | Radio |
| --- | --- | --- | --- | --- |
| `heltec_vision_master_t190` | Vision Master T190 (HT-VMT190) | 320x170 ST7789V3, SPI, through deki-display | BOOT and USER buttons, through deki-input | SX1262 LoRa, through deki-lora |

The T190 is an ESP32-S3R8 board (8 MB octal PSRAM) with 16 MB flash, built with ESP-IDF.

**Status: runs on hardware** (display, buttons, LoRa radio). Pins come from Heltec's own schematic (listed below). If something is wrong on your board, fix it in your project's copy and please open an issue.

[Deki](https://dekiengine.com) is a modular C++ engine for embedded systems and desktop, with a visual editor. Every capability is a package, and a board is one too: this package has no code, only a description of each board and the scene that boots it.

## Install

Package Manager in the Deki Editor, or `DekiEditor --packages-add deki-heltec-boards <project>`. It brings `deki-esp32-integration`, `deki-display`, `deki-input`, `deki-gpio`, `deki-spi` and `deki-lora` with it.

Then pick the board in the Build panel, or:

```
DekiEditor --tool set_active_platform --args '{"platform_id":"heltec_vision_master_t190"}' <project>
```

## The copy is yours

Choosing a board copies `platforms/<id>/` from this package into your project. Edit it there: the platform in the Build panel's editor, the boot scene like any scene.

When this package updates a board, the Build panel shows **update available**. **Update** takes the package's changes and keeps yours. **Restore defaults** goes back to the package's version. The command line has `update_platform` and `restore_platform`.

## Vision Master T190

Boot order, as the boot scene lists it:

1. GPIO 7 low. It drives the gate of the P-channel switch that feeds the panel (VTFT_Ctrl): low is on.
2. SPI bus: SPI2 (SCK 38, MOSI 48), started by deki-spi's `SPIBusComponent`. The display has it to itself.
3. Display: deki-display's `DisplayPanelComponent`. ST7789V3, 170x320 shown in landscape, at 80 MHz (CS 39, DC 47, reset 40). The 170 columns sit in the middle of the controller's 240, so `offsetX` is 35. The panel is IPS, so its colours are inverted (`invertColor`), and it takes blue first (`rgbOrder` off; checked on a board). The backlight is an AW9364 LED driver enabled by GPIO 17, held high. The panel's TE line is not wired, so frames are kept in step with its refresh by reading its scanline back on its data line (`scanlineSync`, `readsOnMosi`): no frame tears.
4. BOOT button: GPIO 0, as the Tab key.
5. USER button: GPIO 21, as the Enter key. With these two, Tab moves a deki-2d menu's focus to the next control and Enter presses it. Change `key` in your copy for other keys.
6. LoRa: SX1262 (Heltec's RA-62 module) on its own SPI bus, SPI3 (SCK 9, MOSI 10, MISO 11), CS 8, BUSY 13, RESET 12, DIO1 14, a 1.8 V TCXO on DIO3 and DIO2 switching the antenna. Set for Europe: 868.1 MHz, 14 dBm, 1% duty cycle. Change `frequencyHz` (and the power and duty cycle) in your copy for another region, such as 915 MHz in the Americas. The board also comes without a radio (HT-VMT190) and for 470-510 MHz (HT-VMT190-LF): on the first nothing answers and the boot carries on.

Set up by this package: display, backlight, both buttons, LoRa.

Not set up:

- Battery reading: GPIO 6 through a 390k/100k divider, switched on by GPIO 46 (ADC_Ctrl). Deki has no ADC component yet.
- VEXT (GPIO 5): the switched 3.3 V rail for the SH1.0 QuickLink sensor port (I2C on SDA 2, SCL 1) and the header's VEXT pin. Left off; add a GPIO Pin Setup step with GPIO 5 high in your copy to power a sensor.
- The 32.768 kHz crystal on GPIO 15 and 16.

The RST button resets the chip. Hold BOOT while pressing RST to start the ROM bootloader, if the board ever stops showing up as a port.

Sources: Heltec's [schematic](https://resource.heltec.cn/download/HT-VMT190/HT-VMT90%20Schematic%20Diagram.pdf) (V0.5, 2024-06-19), [datasheet](https://resource.heltec.cn/download/HT-VMT190/HT-VMT190%20Datasheet.pdf) and [display datasheet](https://resource.heltec.cn/download/HT-VMT190/SPEC%20N190-1732TBWPG01-C30%20VER%20B.pdf) (N190-1732TBWPG01-C30, ST7789V3), and the LoRa settings Meshtastic runs on this board ([`variant.h`](https://github.com/meshtastic/firmware/blob/master/variants/esp32s3/heltec_vision_master_t190/variant.h)). Heltec's datasheet says 16 MB PSRAM; the chip is an ESP32-S3R8, which reports 8 MB.

## Community

Questions, ideas and what you made with Deki: [the Deki Discord](https://dekiengine.com/discord/).

## License

Apache 2.0. See [LICENSE](LICENSE).
