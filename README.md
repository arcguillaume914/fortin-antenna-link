# Fortin AM antenna protocol

Documentation of the link between the antenna module and the control box of a Fortin e400 remote starter. It covers the connector pinout, the signal format, the command codes, and how to send commands to the box from a microcontroller.

## Overview

- The antenna module is a radio receiver. It demodulates the remote's AM signal and outputs it as a digital signal on one wire.
- The remote uses fixed codes: every press of a given button sends the same 24-bit code.
- The code format is a widespread one used by garage door and gate remotes. Tools and libraries usually call it *EV1527*, *Princeton* or *rc-switch protocol 1*.
- The box only reads the timing of the pulses on the data wire, so a microcontroller can replace the antenna.

## Connector pinout

| Wire | Function | Notes |
|---|---|---|
| +5 V | Power | Supplied by the box |
| GND | Ground | |
| LED | Status LED | 5 V square wave, about 1 Hz |
| DATA | Receiver output | Read by the box |

DATA sits at about 2.1 V when high with the box connected, and 0 V when low.

When no remote is transmitting, DATA carries random noise. This is the receiver picking up background static and is ignored by the box.

## Signal format

The signal is built from a base time unit **T ≈ 440 µs**. Each symbol is a high pulse followed by a low pulse:

| Symbol | High | Low |
|---|---|---|
| Bit 0 | 1 T | 3 T |
| Bit 1 | 3 T | 1 T |
| Sync | 1 T | 31 T |

A frame is one sync followed by 24 bits, most significant bit first, for a total of about 56 ms. The remote repeats the frame continuously while the button is held, up to about 3 seconds.

The 24 bits are split in two:

| Bits | Content |
|---|---|
| First 20 | Remote identifier, unique to each remote |
| Last 4 | Button pressed |

## Commands

Codes captured from the tested remote (identifier `0x55634`):

| Command | Action | Code (hex) | Code (decimal) |
|---|---|---|---|
| CMD1 | Start | `0x556344` | 5595972 |
| CMD2 | Kill / stop | `0x556348` | 5595976 |
| CMD3 | Lock | `0x556341` | 5595969 |
| CMD4 | Unlock | `0x556342` | 5595970 |
| CMD5 | Trunk | `0x55634C` | 5595980 |

CMD5 sets the button bits of both CMD1 and CMD2. Its function on the box has not been identified.

Another remote will have a different identifier. The last hex digit for each button stays the same: `4` start, `8` stop, `1` lock, `2` unlock.

## Reading your own codes

Any of these will capture a button press and display the code:

- **Flipper Zero**, Sub-GHz read mode. The code appears as "Princeton 24-bit".
- **433 MHz receiver module** on an Arduino or ESP board with the receive example from [rc-switch](https://github.com/sui77/rc-switch).
- **Logic analyzer** on the DATA wire, decoded using the timings above.

The radio frequency (433.92 or 315 MHz) is printed on the SAW filter, the small metal component on the antenna board. The logic analyzer method does not depend on it.

## Sending commands from a microcontroller

### Wiring

```
MCU pin ──[ 1 kΩ ]──► box DATA
MCU GND ────────────► box GND
```

- Disconnect the antenna's DATA wire from the box.
- Hold the pin low when idle. The box expects a silent line between commands.
- Use a pin that does not toggle during boot. On ESP32 and ESP8266, GPIO 4, 13 and 14 are safe.
- The LED wire is 5 V. Do not connect it to a 3.3 V input without a divider.
- The box's +5 V can power a small board, but not an ESP32 with Wi-Fi active.

### Example with rc-switch

```cpp
#include <RCSwitch.h>
RCSwitch tx = RCSwitch();

void setup() {
  tx.enableTransmit(4);      // pin wired to box DATA
  tx.setProtocol(1);         // EV1527 / Princeton timing
  tx.setPulseLength(440);    // T in µs
  tx.setRepeatTransmit(8);   // frames per command
}

void loop() {
  tx.send(5595969, 24);      // CMD3, lock
  delay(5000);
  tx.send(5595970, 24);      // CMD4, unlock
  delay(5000);
}
```

Send each command at least 4 or 5 times. The original remote never sends fewer than 8.

The same code drives a 433 or 315 MHz transmitter module if you prefer to send over the air instead of by wire.

## Security

The codes are fixed, with no rolling counter and no encryption. Anyone who records a button press can replay it to start, lock or unlock the vehicle. Use this information only on a vehicle you own.
