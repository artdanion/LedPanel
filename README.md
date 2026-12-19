# LedPanel – SiSi Grant Ticker

A scrolling LED ticker on a Raspberry Pi Pico W: 20 POOP16D panels (160 × 32 pixels),
driven by the [upcycle](https://git.devlol.org/devlol-systems/upcycle) library,
messages over MQTT.

The panel shows a bouncing logo. A new MQTT message scrolls across in rainbow colours.
After every fifth pass, or on request, Nyan Cat runs across once, then the logo returns.
The logo can also be called back at any time (`SGT/mode` `sisi`).

## Build

1. Install [PlatformIO](https://platformio.org/) (VS Code extension or CLI).
2. Copy `include/secrets.example.h` to `include/secrets.h` and enter WiFi and MQTT
   credentials. `secrets.h` is in `.gitignore`.
3. `pio run -t upload` (hold BOOTSEL while plugging in the Pico on the first upload).

Core 0 handles WiFi and MQTT, core 1 drives the panels.

## MQTT topics

| Topic | Payload | Effect |
|---|---|---|
| `SGT/msg` | text | scrolls the text (after the current pass) |
| `SGT/font` | `1`–`4` | FreeMonoBoldOblique12pt, FreeSansOblique9pt, FreeMono9pt, FreeSansOblique12pt |
| `SGT/speed` | `1`–`100` | scroll speed of the text |
| `SGT/brightness` | `0`–`1` (e.g. `0.5`) | panel brightness |
| `SGT/mode` | `nyan` | one Nyan Cat run across the panel, right away |
| `SGT/mode` | `sisi` | back to the bouncing SiSi Grant logo, right away; it stays until the next message |

Example:

```
mosquitto_pub -h <broker> -u <user> -P <password> -t SGT/mode -m nyan
```

## Pins

| Signal | GPIO |
|---|---|
| Data (one per chain) | from 0 |
| SCK | 16 |
| ADR1 / ADR0 | 17 / 18 |
| HP | 19 |
| BLANK | 20 |
| GDX (GDR, GDG, GDB) | 21 |
| REGSEL | 22 |
| CENA | 26 |

The panel layout (position and rotation of each panel in the chain) is the
`POOP16D_Canvas` table in `src/main.cpp`.
