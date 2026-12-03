# Protocol reference

Technical detail behind the [top-level README](../README.md). The antenna module is an OOK/ASK radio receiver. Its DATA wire carries the demodulated output: random noise when no remote is transmitting, and EV1527 24-bit fixed-code frames while a remote button is held.

## Electrical (DATA wire)

| Condition | High level |
|---|---|
| Box connected, normal operation | 2.09 V |
| Box DATA wire disconnected, high-impedance probe | 3.8 V |

The box input is resistive, about 2.2–2.5 kΩ to ground. The receiver drives the line through about a 2 kΩ series resistor. The 2.09 V high is the result of those two resistances dividing the receiver's 3.8 V output.

The box threshold is below 1.79 V; it still accepted commands with the line pulled to that level, leaving at least 0.3 V of margin in normal operation.

A listener connected in parallel should be high impedance, above 100 kΩ. A 10 kΩ load pulls the line to 1.79 V; 4.7 kΩ reaches the threshold. 2.09 V is a marginal logic high for most microcontrollers, so reading the line in parallel requires a comparator or Schmitt stage with a threshold near 1 V and high input resistance. A logic analyzer reads it directly because its fixed threshold is low.

## Receiver behaviour

With no transmitter present, the receiver's AGC runs at full gain and squares up background noise. The result is continuous pulse widths from 5 µs to 1.3 ms with no base unit. These pulses are noise, not data bits.

At the start of a burst the first 50 ms or so is unusable while the AGC settles, so the first one or two frames fail to decode. A valid frame is available within 100–150 ms of the button press.

The module's status LED toggles at about 1 Hz and couples into the DATA line, corrupting roughly one frame per second. Frames repeat about 18 times per second, so the corruption is not significant.

The LED pattern depends on the lock state; see [Status LED](../README.md#status-led).

A glitch landing inside the sync gap can split it. A decoder that locks on the first half reads the code shifted right by one bit. Requiring two consecutive matching frames rejects this.

## Timing

Measured over nine captures.

| Element | Nominal | Measured |
|---|---|---|
| Unit T | RC oscillator | 434–445 µs |
| Short pulse (1 T) | T | 432–446 µs |
| Long pulse (3 T) | 3 T | 1300–1340 µs |
| Bit period (4 T) | 1.76 ms | 1.74–1.78 ms |
| Sync low (31 T) | 13.6 ms | 13.4–15.4 ms |
| Frame (128 T) | 56.2 ms | 55.4–56.6 ms |

The frame rate is about 17.8 frames per second.

## Bit layout

24 bits, most significant first: a 20-bit identifier followed by a 4-bit key.

```
 0101 0101 0110 0011 0100   |  k3 k2 k1 k0
 └──── ID = 0x55634 ────┘   |  └── button ──┘
```

The identifier is factory-programmed in the remote and does not change. The box learns it and then accepts only frames that carry it.

The key has one bit per EV1527 input K0–K3. CMD5 (`1100`) is the combination of CMD1 and CMD2; the box cannot distinguish a dedicated button from two pressed at the same time.

## Decoding a received signal

1. Measure every high and low pulse width.
2. Find a low longer than 8 ms. This is the sync gap; the next rising edge starts a frame.
3. Read 24 (high, low) pairs. A pair with high shorter than low is `0`; high longer than low is `1`. Reject any pair outside roughly 1:3 or 3:1, allowing ±40 %.
4. Require another sync gap after the frame.
5. Accept a code only when two consecutive frames match. This rejects noise, AGC settling, the LED glitch and the shift artifact, and still catches the shortest observed press of about 0.45 s.

Idle noise does not pass steps 3 to 5, so no squelch is needed.

## Driving the box in place of the receiver

See [`example/`](../example/) for the code. A 3.3 V push-pull GPIO through a 1 kΩ resistor to the box DATA line presents about 2.3–2.4 V, above the level the receiver normally provides. Disconnect the receiver's DATA wire first.

When idle, hold the pin low. The box's decoder treats a low line as an open-ended sync gap and waits for the next valid frame.

Each command is a sync (1 T high, 31 T low) followed by 24 bits most significant first, where `0` is 1 T high and 3 T low, and `1` is 3 T high and 1 T low. Repeat the frame at least four or five times; the real remote never sends fewer than about eight. T is 440 µs, and decoders tolerate about ±25 %.

Use a pin that stays low during boot. On ESP32 and ESP8266, GPIO 4, 13 and 14 are suitable. The LED wire is 5 V and needs a divider before any 3.3 V input.

## Over the air

The same codes can be sent with a 433 or 315 MHz ASK transmitter module, or a Flipper Zero in Sub-GHz mode as "Princeton 24-bit". The exact frequency is printed on the receiver board's SAW filter; the DATA line does not indicate whether it is 433.92 or 315 MHz.

## Security

The codes are fixed, with no rolling counter and no encryption. The same 24 bits are sent on every press, so any device that can record and replay a 433 MHz signal can trigger the box. The identifier only prevents cross-talk with neighbouring devices. Use this information only on a vehicle you own.
