# Example

`example.cpp` sends commands to the Fortin box from a microcontroller in place of the antenna module, using [rc-switch](https://github.com/sui77/rc-switch).

## Wiring

- Disconnect the antenna's DATA wire from the box.
- Connect the MCU pin (GPIO 4 here) to the box's DATA wire through a 1 kΩ resistor, and the MCU's GND to the box's GND.
- Hold the pin low when idle (rc-switch does this). The box expects a silent line between commands.
- Use a pin that does not toggle during boot. On ESP32 and ESP8266, GPIO 4, 13 and 14 are safe.
- The LED wire is 5 V. Do not connect it to a 3.3 V input without a divider.
- The box's +5 V can power a small board, but not an ESP32 with Wi-Fi active.

## Signal

rc-switch protocol 1 (EV1527 / Princeton), T = 440 µs, 24-bit codes sent most significant bit first:

| Symbol | High | Low |
|---|---|---|
| Bit 0 | 1 T | 3 T |
| Bit 1 | 3 T | 1 T |
| Sync | 1 T | 31 T |

Each frame is a sync followed by 24 bits. The example sends each one 8 times.

## Commands

Codes from the tested remote (identifier `0x55634`):

| Command | Action | Hex | Decimal |
|---|---|---|---|
| CMD1 | Start | `0x556344` | 5595972 |
| CMD2 | Stop | `0x556348` | 5595976 |
| CMD3 | Lock | `0x556341` | 5595969 |
| CMD4 | Unlock | `0x556342` | 5595970 |
| CMD5 | Trunk | `0x55634C` | 5595980 |

Your remote will have a different 20-bit identifier, but the last hex digit is the same for each button. To read your own codes, capture a button press with a Flipper Zero (Sub-GHz read, shown as "Princeton 24-bit") or an rc-switch receiver.

## Note

The codes are fixed, with no rolling counter and no encryption. Use this only on a vehicle you own. See the top-level [README](../README.md) and [docs/protocol.md](../docs/protocol.md) for the full writeup.