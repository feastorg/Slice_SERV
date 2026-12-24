# Servo Controller (SERV)

A five-channel hobby-servo slice. The Nano makes one pulse signal for each of
five standard 3-wire servos, and the slice makes their supply: 5 or 6 V
from the bus 12 V for small servos, or an external 4.8 to 8.4 V supply for
large ones. It picks the source by itself, and the bus E-stop cuts servo power
in hardware. [Servo supply](docs/servo-supply.md) has the thresholds, the
protection and the numbers behind the ratings.

**Board:** S, 70 × 100 mm, 2 layers · **MCU:** Arduino Nano, socketed ·
**Generation:** G3 · details in [`slice.yaml`](slice.yaml)

**Site:** [schematic, board renders, fab outputs and case](https://feastorg.github.io/hardware/Slice_SERV/)

## Connections

Everything leaves on the front edge. The board carries the same labels.

| Ref | Label on the board | What it carries |
| --- | --- | --- |
| J2 | 1 | servo 1, nearest the Nano's USB end |
| J3, J4, J5, J6 | 2, 3, 4, 5 | servos 2 to 5 |
| J7 | EXT IN, 4.8-8.4V, 10A MAX | external servo supply: + is the terminal nearest the corner, − the one nearest the servo headers |

The servo headers take the common hobby plug: SIG, +, GND, with GND at the
board edge. The supply is the middle pin, so a plug put on backwards does no
harm. A plug put on one pin to the side is not protected against.

## Ratings

| | |
| --- | --- |
| Bus supply | 12 V: for the servos 1.3 A at 6.1 V and 2 A |
| Servo rail from the bus | 5.1 V, or 6.1 V with JP6 closed ("6V: CLOSE"); for all five together 2 A until measured on the bench (the regulator is a 3 A part) |
| External supply | 4.8 to 8.4 V, 10 A peak, 7.5 A continuous for all five together |
| Each servo | 3 A peak |

Leave JP6 open for servos that are not rated for 6 V. Do not connect a
2-cell lithium battery (8.4 V) to servos that are not rated for it: the rail
follows the external supply.

An external supply switches the bus supply off by itself. A reversed one is
blocked. One above about 9.8 V is cut off, but do not count on that: if 12 V
is plugged in while the slice runs, the servos see up to 11 V for a few
microseconds.

## E-stop

While the bus E-stop is low, open or unplugged, or the slice's 5 V is below
2.9 V, both servo supplies are off, the rail is discharged and the signal lines
are released. Servos go limp: a load they hold up will drop. The rail falls
below 3 V in 8 to 9 ms with one servo holding, and within about 60 ms with none
(simulated).

**Power returns by itself when the stop is released**, and 0.12 to 0.28 s after
the 5 V comes back. Firmware must hold its pulses until it is told to run again.

For bench use without a backplane, close JP5 ("BENCH"), and connect 12 V, or
USB and an external supply. JP5 pulls the e-stop input high through R26
(10 kΩ), so the slice runs with pin 6 open, and a LOW on pin 6 still stops it.
With an external supply alone the Nano is dead and the servo rail stays off.
Do not run it from USB alone: about 4 V reaches the +12V net through U1 and can
start the servo buck from the USB port. Open JP5 before the slice goes into a
Loaf: closed, it also pulls the shared stop line high, so an open line no longer
stops any slice on it.

## Nano pin map

| Pin | Net | Purpose |
| --- | --- | --- |
| D2 | ESTOP_SNS | E-stop, LOW = stop, from the buffer U2 through R3 (1 kΩ) |
| D3 | INT | bus INT, through JP3 |
| D4 | SYNC | bus SYNC, through JP4 |
| D5 | LED | status LED (WS2812B, D1) |
| D6 to D10 | PWM1 to PWM5 | servos 1 to 5, through U6 and 1 kΩ |
| A4, A5 | I2C_DAT, I2C_CLK | bus I2C, through JP2 and JP1 |
| A6 | RAIL_SNS | servo rail, halved (R18, R19) |
| A7 | EXT_SNS | about 5 V while an external supply is present, otherwise 0 V |

A6 and A7 are analog inputs only: read them with `analogRead`.

## Status

- Built: not yet built. The silkscreen title reads "BREAD Slice / Servo /
  Controller / SLC_SERV / G3 r1 12-2026".
- Assembly: solder by hand the Nano (A1), C26, D1, J1 and J2-J7. The other
  82 parts have JLC numbers. Seven sit on the bottom side: the logic
  regulator's six and C7, the LED's capacitor.
- Assembly: snap the JLC panel's rails off and sand the edge before soldering
  the hand parts; a break-off tab sits partly in front of D1.
- Tested: no bench records. The servo supply is checked in simulation, with
  simplified models: `python3 hardware/sim/check.py`.
- Known limits:
  - At 3 A, U3 can pass its 125 °C limit in still air: I estimate 111 to
    127 °C with 40 °C air at the board. Hence 2 A until measured on the bench.
  - The voltage ratings and breaking currents of F1 and F2 are not confirmed;
    the fuse maker's datasheets have not been read. Fuse a large battery at the
    battery too.
  - The headers' 3 A per pin is the usual catalogue value, not read from the
    maker's datasheet.
  - The E-stop is one channel: a shorted Q2 would leave an external supply on.
  - Not measured: a servo plug on its header against the case lid (21.6 mm
    of room; about 17 mm expected).
  - Build option B (12 V to the Nano's VIN) is not offered.

## Parts with no direct replacement

U5 (LM74800) comes from one maker and nothing else fits its pads. It does four
jobs here: ideal diode, high-side switch, soft start and overvoltage cut-off.
U3 (LMR33630), Q3 (DMP6023LE) and L2 (XAL6060-103) also come from one maker
each; Bourns SRP6060FA-100M fits L2's pads.

## Use

Firmware: `firmware/SERV.ino` in this repo is for the first board revision and
does not match this one: it uses D5, D6, D9, D10 and D11, and it does not read
the e-stop. Firmware for this board reads the e-stop (D2) with no internal
pull-up, as
[Slice firmware](https://github.com/feastorg/bread-infra/blob/main/spec/slice/firmware.md#e-stop-input)
requires of a G3 board.

---

<div align="center">
  <p>
    <img src="https://img.shields.io/badge/Developed_by-UWO--FAST-orange" alt="Developed by UWO-FAST">
    <img src="https://img.shields.io/badge/Powered_by-Open_Source-blue" alt="Powered by Open Source">
  </p>
</div>
