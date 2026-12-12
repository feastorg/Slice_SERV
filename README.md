# Servo Controller (SERV)

A five-channel hobby-servo slice. The Nano generates a PWM signal for each
of five 3-wire servo outputs, and a jumper header selects the servo supply:
the bus +12V, the slice's +5V, or a custom supply wired to its own terminal.

**Board:** S, 70 × 100 mm · **MCU:** Arduino Nano, socketed ·
**Generation:** G3 · details in [`slice.yaml`](slice.yaml)

**Site:** [schematic, board renders, fab outputs and case](https://feastorg.github.io/hardware/Slice_SERV/)

## Connections

The servo terminals and the supply header sit on the right-hand (front)
edge, top to bottom. On this board the bus socket is J2, so J1 is the I2C
connector.

| Ref | Label on the board | What it carries |
| --- | --- | --- |
| J3 | M1: GND PWR PWM | pin 1 PWM1_G (PWM1 through the e-stop gate), pin 2 servo supply (PWR), pin 3 GND |
| J4 | M2: GND PWR PWM | as J3, PWM2_G |
| J5 | M3: GND PWR PWM | as J3, PWM3_G |
| J6 | M4: GND PWR PWM | as J3, PWM4_G |
| J7 | M5: GND PWR PWM | as J3, PWM5_G |
| J9 | PWR SEL: 5V IN 12V | pin 1 +12V, pin 2 PWR, pin 3 +5V |
| J10 | — | pin 1 PWR, pin 2 CSTM |
| J8 | CSTM IN: − + | pin 1 CSTM (+), pin 2 GND (−) |
| J1 | 5V I2C Connector (bottom side) | pin 1 GND, pin 2 +5V, pin 3 SDA, pin 4 SCL (JST-SH) |

Pin 1 of each servo terminal (PWM) is the one at the top, nearest the top
edge of the board.

J9 selects the servo supply. Its silkscreen reads 5V, IN, 12V from the
bottom pin up, matching the copper: +12V on pin 1 (the top pin, square
pad), PWR on pin 2 and +5V on pin 3 (the bottom pin).

| Servo supply | Jumper |
| --- | --- |
| bus +12V | J9 pins 1–2 (top and middle) |
| slice +5V | J9 pins 2–3 (middle and bottom) |
| custom, from J8 | J10 pins 1–2 |

The copper carries up to 2 A to each servo, and in total 2.4 A through J9 or
3 A through J10, at a rise of about 10 °C (IPC-2221, 1 oz). The slice's +5V
comes from the 2 A buck that also runs the Nano.

Fit one jumper only. Check PWR against a servo terminal's GND with a meter
before connecting a servo.

The e-stop gates the servo signals in hardware: U2 (74LVC1G17) buffers the
bus E-stop, and U3-U5 (74LVC2G08) AND it with each PWM line. While the
E-stop is low, open or unwired, every servo signal pin is held low and the
servos get no pulses. R5-R9 (100k) hold the PWM inputs low while the Nano
resets. For bench use without a backplane, close the BENCH jumper JP1
(silked "OPEN IN LOAF"); open it again before the slice goes into a loaf.

J1 is a 4-pin JST-SH with the Qwiic pin order, but its supply pin is +5V
and SDA/SCL swing to 5 V. Plug in only 5 V I2C devices.

## Nano pin map

| Pin | Net | Purpose |
| --- | --- | --- |
| D2 | ESTOP_SNS | E-stop, LOW = stop: bus E_STOP through 1 kΩ (R1), 100 kΩ to GND (R2), buffered by U2, read through R4 (1 kΩ) |
| D3 | INT | bus INT |
| D4 | SYNC | bus SYNC |
| D5 | PWM2 | servo 2 (J4) |
| D6 | PWM1 | servo 1 (J3) |
| D7 | LED | status LED (WS2812B, D1) |
| D9 | PWM3 | servo 3 (J5) |
| D10 | PWM4 | servo 4 (J6) |
| D11 | PWM5 | servo 5 (J7) |
| A4, A5 | I2C_DAT, I2C_CLK | bus I2C, also J1 |

The status LED is on D7 here, not D5 as on most slices.

## Status

- Built: not yet built. The silkscreen title reads "G3 r1 12-2026".
- Tested: none recorded.
- Known issues: [#7](https://github.com/feastorg/Slice_SERV/issues/7)
  (core v1 follow-ups: buck values, input parts, part numbers, the
  actuator e-stop gate and the silk title),
  [#2](https://github.com/feastorg/Slice_SERV/issues/2) (rev B dual-source
  servo rail). Build option B (12 V to the Nano's VIN) is not offered on
  this revision.

## Use

Firmware: `firmware/SERV.ino` in this repo, a sketch that attaches the five
servos with the Arduino Servo library. It does not match this board yet: it
puts servo 1 on D5 and servo 2 on D6, the reverse of the board, and it does
not read the e-stop. Firmware for this board reads the e-stop (D2 on a Nano)
with no internal pull-up, as
[Slice firmware](https://github.com/feastorg/bread-infra/blob/main/spec/slice/firmware.md#e-stop-input)
requires of a G3 board.

---

<div align="center">
  <p>
    <img src="https://img.shields.io/badge/Developed_by-UWO--FAST-orange" alt="Developed by UWO-FAST">
    <img src="https://img.shields.io/badge/Powered_by-Open_Source-blue" alt="Powered by Open Source">
  </p>
</div>
