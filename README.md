# ESP32 BT Audio V2

A Bluetooth audio receiver and line-in switcher built on the original ESP32, with an SSD1306 OLED and four buttons. No PSRAM required.

Forked from [WillyBilly06/ESP32-A2DP-SINK-WITH-CODECS-UPDATED](https://github.com/WillyBilly06/ESP32-A2DP-SINK-WITH-CODECS-UPDATED), trimmed to Bluetooth Classic only. BLE, the LED matrix, rotary encoders and the companion app are disabled.

## Features

- Codecs: SBC, AAC, aptX, aptX HD, aptX LL, LDAC and Opus
- Relay-switched line input, with the selected mode saved across reboots
- OLED screens for connection info, track metadata, FFT, waveform and settings
- 3-band EQ with presets, bass boost, channel flip and DSP bypass
- AVRCP metadata, playback control and volume
- Startup, pairing and connected sounds from SPIFFS
- Beat LED output

## Hardware

- ESP32-WROOM-32 (or another original dual-core ESP32) with 4 MB flash
- PCM5102A I2S DAC
- SSD1306 128x64 I2C OLED
- Four momentary buttons, wired to ground (internal pull-ups are used)
- Relay for switching between the DAC and the line input (GPIO high = line)
- Conditioning circuit on both ADC inputs for line-in visuals

### Pinout

| Function | GPIO |
|---|---:|
| I2S BCK | 27 |
| I2S LRCK | 25 |
| I2S DATA | 4 |
| OLED SDA | 21 |
| OLED SCL | 22 |
| Previous button | 16 |
| Play/pause button | 18 |
| Next button | 17 |
| Mode button | 19 |
| Line relay control | 32 |
| Line-in ADC, left | 35 |
| Line-in ADC, right | 33 |
| Beat LED | 5 |

Pins come from `sdkconfig` and can be changed in `idf.py menuconfig`, except the right ADC channel (set in `audio/line_input_capture.h`).

## Controls

| Button | Press | Hold |
|---|---|---|
| Mode | Next screen | 1 s: switch Bluetooth / line-in (reboots) |
| Play | Play/pause (line-in: mute) | 3 s: disconnect and enter pairing |
| Previous | Previous track | Volume down |
| Next | Next track | Volume up |

On the **waveform** screen, Previous and Next change the waveform gain.

On the **settings** screen:

- Previous and Next move between rows.
- Play opens an EQ row, or toggles an on/off row.
- With an EQ row open, Previous and Next change the value. Play saves and closes it.

Line-in mode skips the metadata and settings screens. Volume buttons only work in Bluetooth mode.

## Build and flash

Use the patched ESP-IDF bundled in `esp-idf/` (v5.5.2). A stock ESP-IDF install lacks the codec patches.

```powershell
git clone --recurse-submodules https://github.com/makmal0962/ESP32_BT_Audio_V2
cd ESP32_BT_Audio_V2\esp-idf
.\install.ps1 esp32
. .\export.ps1
cd ..\bt_audio_sink
idf.py build
idf.py -p COM3 flash monitor
```

`flash` also writes the SPIFFS image (sounds and animations) from `bt_audio_sink/data/`.

Do not run `idf.py set-target`. It regenerates `sdkconfig` from `sdkconfig.defaults`, which targets 8 MB flash with BLE enabled.

## First use

1. Power the board in Bluetooth mode.
2. Pair your phone with **ESP32 BT HD Audio**.
3. Start playback.

## Flash layout

| Partition | Offset | Size |
|---|---:|---:|
| nvs | 0x9000 | 24 KB |
| phy_init | 0xF000 | 4 KB |
| factory | 0x10000 | 2432 KB |
| spiffs | 0x270000 | 1600 KB |

There is a single app partition, so updates are over USB only.

## Project layout

```
bt_audio_sink/
  main/
    main.cpp      startup, buttons, mode switching
    audio/        I2S output, render pipeline, sounds, line-in capture
    bt/           A2DP sink and AVRCP
    display/      OLED screens
    dsp/          EQ and effects
    storage/      NVS settings
  data/           sounds and animations for SPIFFS
esp-idf/          patched SDK
```

## Credits

Based on work by [WillyBilly06](https://github.com/WillyBilly06). Uses [u8g2](https://github.com/olikraus/u8g2), [u8g2-hal-esp-idf](https://github.com/mkfrey/u8g2-hal-esp-idf) and [esp-dsp](https://github.com/espressif/esp-dsp).