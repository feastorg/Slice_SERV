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

**A shorted servo lead is not switched off quickly.** On the external supply only F2 (10 A)
protects the headers, whose pins take 3 A each, and the Nano cannot cut the servo rail.
Fit a fuse at the external supply that matches the servos you use.

**F2 is a red 10 A MINI blade fuse** in a holder beside J7. When it blows, the bus supply takes over by itself
(`ext:0`), so change it with both supplies off. A shorted servo is the likely cause: find that first. **Fit
10 A only:** up to 30 A fits the same holder, and then the board's copper is the fuse.

## Ratings

| | |
| --- | --- |
| Bus supply | 12 V: for the servos 1.3 A at 6.1 V and 2 A |
| Servo rail from the bus | 5.1 V, or 6.1 V with JP6 closed ("6V: CLOSE"); for all five together 2 A until measured on the bench (the regulator is a 3 A part) |
| External supply | 4.8 to 8.4 V, 10 A peak, 7.5 A continuous for all five together; 5 A continuous if its negative is joined to the Loaf's |
| Each servo | 3 A peak |

Leave JP6 open for servos that are not rated for 6 V. Do not connect a
2-cell lithium battery (8.4 V) to servos that are not rated for it: the rail
follows the external supply.

An external supply switches the bus supply off by itself. One above about
9.8 V is cut off, but do not count on that: if 12 V is plugged in while the
slice runs, the servos see up to 11 V for a few microseconds.

**Use an external supply whose negative is not joined to the Loaf's.** A laptop on the
Nano's USB can join them too. Commands come over USB, so check this first: with an earthed
computer and an earthed supply the negatives are joined. If they are joined, much of the servo current returns through
the bus ground, also with everything wired correctly, because the board's own ground is a
better path than most supply leads. By calculation 4.8 of 7.5 A go that way with a lead of
1 m of AWG18 (21 mΩ). At 10 A one bus pin then carries 3.1 A, over its 3 A. If you must
join them, make J7's − lead short and thick, 5 mΩ or less (0.4 m of 1.5 mm² wire), and keep
the load at 5 A or less.

**A reversed external supply is blocked only while its negative is separate
from the Loaf's.** If they are joined, by one shared supply or through a laptop
on the Nano's USB, swapped wires at J7 short the supply through the bus ground,
and F2 does not see it. Fit a 10 A fuse at the supply's +, and check the
polarity with a meter.

**Connect J7's − first and remove it last,** with the supply off. With − loose
and the negatives joined, the whole servo current returns through the
bus ground, which is not made for it.

## E-stop

While the bus E-stop is low, open or unplugged, or the slice's 5 V is below
2.9 V, both servo supplies are off, the rail is discharged and the signal lines
are released. Servos go limp: a load they hold up will drop. The rail falls
below 3 V in 8 to 9 ms with one servo holding, and within about 60 ms with none
(simulated).

**Power returns by itself when the stop is released**, and 0.12 to 0.28 s after
the 5 V comes back. Firmware must hold its pulses until it is told to run again.

The 5 V buck starts at about 7.6 V on the bus (8.1 V at most) and stops at about 6.7 V (7.4 V at
most), so it stays off while only USB feeds the Slice. D7 keeps USB off the 12 V: on USB alone this
Slice puts under 0.5 V across 1 kΩ on the bus. Unplug USB before you switch the Loaf off all the same:
other Slices may lack this diode, and then put about 4 V there.

**If the 12 V fails while USB is in, the Nano goes on,** as long as the stop line is fed:

- **Servos on the bus supply** go limp, and a load they hold up will drop. The sketch prints
  `ERR: RAIL` and stops the pulses. When the 12 V returns, **the servo power comes back by itself**: a
  servo may twitch, but it gets no pulses until its own new `SET`. If the 12 V returns before the
  `ERR: RAIL`, the servos go on as if nothing had happened.
- **Servos on an external supply** keep their power and go on holding.

If the stop line is fed by a controller that fails with the 12 V, all servos lose their power. It comes
back by itself with that line.

Without USB, a bus dip below about 7.4 V cuts the servo power from either source, and a load the
servos hold will drop.

**First power-up:** follow [docs/testing.md](docs/testing.md), on the bench, with JP5 open.

For bench use without a backplane, close JP5 ("BENCH"), and connect 12 V, or
USB and an external supply. JP5 pulls the e-stop input high through R26
(10 kΩ), so the slice runs with pin 6 open, and a LOW on pin 6 still stops it.
With an external supply alone the Nano is dead and the servo rail stays off.
USB alone runs the Nano but no servos. Open JP5 before the slice goes into a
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
- Assembly: solder by hand the Nano (A1), C26, D1, F2, J1 and J2-J7. The other
  88 parts have JLC numbers. Ten sit on the bottom side: the logic
  regulator's eight, D7, and C7, the LED's capacitor.
- Assembly: snap the JLC panel's rails off and sand the edge before soldering
  the hand parts; a break-off tab sits partly in front of D1.
- To buy for F2: the holder (Keystone 3568) and the fuse, Littelfuse 0297010.L (pack of 50) or
  0297010.H (100). The .WXNV version is the same fuse in a pack of 3000.
- Tested: no bench records. The servo supply is checked in simulation, with
  simplified models: `python3 hardware/sim/check.py`.
- Known limits:
  - At 3 A, U3 can pass its 125 °C limit in still air: I estimate 111 to
    127 °C with 40 °C air at the board. Hence 2 A until measured on the bench.
  - F2 breaks 1000 A at 32 V DC (Littelfuse MINI 32 V datasheet, revised 2024-09-27). F1's
    voltage rating and breaking current are not confirmed: I have not read the datasheet of its series,
    the 466. Fuse a large battery at the battery too.
  - J7's holes are 1.4 mm. I took its pin, 0.9 mm square, from the datasheet of the three-way type
    (Phoenix 1715734), which asks for 1.3 mm; at JLC's tolerance that could come out smaller than
    the pin. J7's own (1715721) has not been read.
  - The headers' 3 A per pin is the usual catalogue value, not read from the
    maker's datasheet.
  - The E-stop is one channel: a shorted Q2 would leave an external supply on. The sketch
    reports that at the next stop that lasts a second, and cannot switch it off.
  - Not measured: a servo plug on its header against the case lid (21.6 mm
    of room; about 17 mm expected).
  - Build option B (12 V to the Nano's VIN) is not offered.

## Parts with no direct replacement

U5 (LM74800) comes from one maker and nothing else fits its pads. It does four
jobs here: ideal diode, high-side switch, soft start and overvoltage cut-off.
U3 (LMR33630), Q3 (DMP6023LE) and L2 (XAL6060-103) also come from one maker
each; Bourns SRP6060FA-100M fits L2's pads.

## Use

Firmware: `firmware/SERV.ino`, a serial sketch for rev B. It does not answer
on the slot I2C bus yet, so a Loaf's controller cannot reach it: commands come over
the Nano's USB only. There is no link timeout. If the computer or its cable fails, the
servos hold their last positions until the e-stop. Build it with `pio run` in `firmware/`;
`make -C test/host` there runs its host tests, after `pio pkg install`. It has
not run on a board.

**Nothing moves at power-up.** The sketch sends no pulses until a command asks
for them. The servo rail does come on by itself, and some servos twitch when
they get power; the sketch cannot prevent that. A servo's first command moves
it at full speed from wherever it stands.

Serial at 115200 baud, one command per line:

| Command | Does |
| --- | --- |
| `SET <1-5> <us>` | Holds a servo at this pulse width, in microseconds. Refused outside its limits. |
| `LIMIT <1-5> <min> <max>` | Sets a servo's limits, inside 500-2500. Send `OFF` for that servo first. |
| `OFF` or `OFF <1-5>` | Stops the pulses of all servos, or of one. If `OK: off` does not come back, send it again. The rail stays on: analog servos go limp, many digital ones hold. |

The limits are 1000-2000 µs after every reset, a quarter turn on most servos.
Widen them only as far as your servo and what it drives can go: a servo pushed
against its end stop draws its stall current.

Every second it prints, for example, `ST estop:0 us:1500,0,0,0,0 rail:5.10 ext:0`:
the pulse widths (0 means no pulses), the servo rail in volts, and `ext:1` while
an external supply is present. Only while a stop has failed (below) ` fault:stop` follows at
the end of the line, so read it by its names, not by its length.

- **E-stop.** The sketch reads D2 with no internal pull-up. While it is LOW there
  are no pulses, `SET` answers `ERR: ESTOP`, and the status LED is red. After
  release the rail comes back by itself, but a servo gets no pulses until its
  own new `SET`. A line begun before the release does not count: it answers
  `ERR: STALE, send it again`. The same goes for one begun before the servo power
  came back. Only an `OFF` always counts, however old it is, and at the end of any
  line, also behind half a line that was cut: `SET 1 15OFF` stops all pulses. With
  anything but spaces behind it, it is no `OFF`.
- **A stop that does not cut the servo power.** One second into a stop the rail must be off. If
  it still reads 3.5 V or more, the sketch prints `ERR: STOP, rail still on` once, and the
  status LED is red and amber in turn. **Switch both supplies off, then pull USB, and do not use
  the board:** a part of the stop has failed, such as a shorted Q2, or U3's pins 2 and 3 bridged.
  `SET` answers `ERR: ESTOP`, and after the release `ERR: STOP, rail has not been off since`,
  with the LED amber, until the rail has been under 3.25 V for 0.1 s. Then each servo needs a new
  `SET`. That the rail has been off does not mean that the board is good.
  - It does not see a stop that ends within the second, a stop that does not get through U2 (its
    output stuck high, or R28 or its joint open: D2 reads the same signal), or a rail that stays
    between 2.6 and 3.5 V. A reset, as when the serial port is opened, forgets the fault until the
    next stop. **So if the LED does not turn red when you press the stop, the stop may not work, and
    no message comes:** switch both supplies off, pull USB, and do not use the board.
  - A good board's rail is under 3 V within 74 ms (simulated). A capacitor that you add to it makes that
    longer: 4700 µF is fine, and with 10 000 µF or more a good board can be reported.
- **Cut lines.** A line that stops for 5 s before its end is dropped then, with the
  answer `ERR: line cut, send it again`, so half a `SET` cannot move a servo later. An
  `OFF` that waits like that counts then. Two `OFF`s in one line, as when the line end
  between `OFF 1` and `OFF 2` was lost, stop all pulses.
- **Lost servo power.** When the rail stays under 3 V for 0.1 s, for example
  because the 12 V is gone while USB keeps the Nano running, the sketch stops all
  pulses and prints `ERR: RAIL, pulses off`. The status LED is amber until the
  next `SET`. `SET` answers `ERR: RAIL` while there is no servo power. When it
  returns, a servo gets no pulses until its own new `SET`. Three dips within a
  second count as lost power too; one or two short ones, as when the source
  changes, are let pass.
- **Lost 5 V.** The Nano restarts, or reads a stop on D2, with the same result.
- **USB power.** `rail:` is measured against the Nano's 5 V. On USB power that can be
  4.5 V: the rail then reads about 11 % high, and the 3 V limit is 2.7 V. The limits of the stop
  check allow for 4.3 V: they are then 3.0 and 2.8 V.
- **Cut pulses.** The sketch lets a pulse end before it stops, because a cut one is a
  position of its own. A reset does cut one, and so does the e-stop's own hardware,
  which switches the signals and the servo rail off at once.
- **Lost serial bytes.** Wait for each reply before the next command: the receive
  buffer holds 63 bytes. When it has been full, the sketch stops all pulses,
  prints `ERR: OVERRUN, pulses off`, and drops everything it receives until the
  line has been idle for 100 ms, because the lost bytes may have been an `OFF`
  and what is left can join up into a position that was never sent. The status
  LED is amber until the next `SET`.
- **Watchdog.** A 250 ms hardware watchdog resets the Nano if the loop hangs. The
  pulses stop and the limits go back to 1000-2000. A line that starts
  `SERV ready.` means that the sketch has just started. It also names what reset
  the Nano, but optiboot hides that from the sketch, and it then usually says
  `unknown`. Recovery works with the "New Bootloader" (optiboot) and with no
  bootloader. With the old one (ATmegaBOOT) the Nano may keep resetting before it
  reaches the sketch, until its power is cycled: I read that in the bootloader's
  source and have not tested it.

---

<div align="center">
  <p>
    <img src="https://img.shields.io/badge/Developed_by-UWO--FAST-orange" alt="Developed by UWO-FAST">
    <img src="https://img.shields.io/badge/Powered_by-Open_Source-blue" alt="Powered by Open Source">
  </p>
</div>
