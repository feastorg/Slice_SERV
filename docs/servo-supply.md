# Servo supply

How SERV makes, selects, protects and cuts the servo rail (`SRV`). The
schematic is `hardware/servo_supply.kicad_sch`; the SPICE check is
`hardware/sim/`. Nothing here has been measured on a board yet.

## The two sources

| Source | Path | Rating |
| --- | --- | --- |
| Bus 12 V | F1 (3 A), D3, U3 (LMR33630), Q3 | 5.1 V, or 6.1 V with JP6 closed; 2 A until measured on the bench (U3 is a 3 A part) |
| External supply on J7 | F2 (10 A), D4, Q1, Q2, both driven by U5 (LM74800) | 4.8 to 8.4 V; 10 A peak, 7.5 A continuous |

The Nano has its own regulator (U1), so a stalled servo does not reset it as
long as the bus stays above about 7.4 V. D7 (B340A) stands between the bus and U1's input, so USB in
the Nano does not reach the bus or U3 through U1. Q9 closes the other way, [U3's enable](#u3s-enable-pin).

F2 is a 10 A MINI blade fuse (Littelfuse 0297010, red) in a Keystone 3568 holder. From Littelfuse's MINI 32 V
datasheet (revised 2024-09-27) and Keystone's drawing 3568 rev. E:

- **It holds 7.5 A for long loads.** The datasheet allows it 8.6 A at 40 °C and 8.0 A at 60 °C. Servos draw
  10 A only while they start or stall.
- **It does not cut at 10 A.** At 13.5 A it opens in 0.75 s to 10 minutes, at 20 A in 0.15 to 5 s, at 35 A
  in 0.08 to 0.5 s. The headers' 3 A pins are the weak point, and F2 does not protect them. The fuse at the
  supply must match the servos.
- **It breaks 1000 A at 32 V DC.** It has 7.42 mΩ itself (cold, typical), so at 8.4 V only a supply under
  about 1 mΩ, leads included, could pass more.
- **Fit 10 A only.** 15 to 30 A fits the same holder, but the terminal is a 10 A part (UL) and so is the
  copper.
- **The blade tips can touch the board:** the blades are 7.5 mm long and the holder is 7.37 mm high. On the
  top layer there is therefore no copper under the holder but that of the blade above it, and 3 mm between
  the two. A rule area and a design rule keep it so.

D4 and C20 stand behind F2, seen from J7. A surge reaches D4 through the fuse, and if D4 shorts, F2 opens.
R13's detector is behind F2 too: when F2 blows, the buck takes over. F2 protects only what comes in at J7. A
supply on a servo header, as in the test of the sketch's check, has no fuse on the board.

## Which one is used

R13 and R14 divide the external input by 1.4545 into U4, a 74LVC1G17. C24
filters it for 7 ms.

| | Typical | Over tolerance |
| --- | --- | --- |
| External supply counts as present | 3.9 V rising | 3.3 to 4.6 V |
| It counts as absent | 2.5 V falling | 1.8 to 3.3 V |
| Distance between the two | 1.4 V | at least 0.75 V |

The limits are the fitted part's (Diodes DS35124, −40 to 125 °C, 4.9 to 5.1 V
on +5 V), with 1 % resistors. Typical means the middle of its range.

Present means that Q5 holds the buck off and Q3 opens. Q1 blocks any current
back into the external supply, and the buck only sources current, so a short
time with both on is harmless. A supply that sags to 3.4 V under load stays
selected, whatever the tolerances.

When the external supply goes away, the buck takes over: after about 20 ms if
the lead comes off, about 11 ms if the supply drops to 0 V. With 1 A of servos
the rail falls to about 2 V in between: servos drop out for a moment, the Nano
does not notice.

## Protection

- **Overvoltage:** U5 opens Q2 above 9.8 V (9.4 to 10.3 V) and closes it again
  below 9.0 V (8.6 to 9.4 V). A 12 V supply that is there from the start
  does not reach the rail. Plugged in while the buck runs, it does for a
  moment, because Q2 is on already: up to 11 V on short, thick leads, above
  9.3 V for 7 µs (simulated). The buck stays off as long as the supply is
  there: A7 high with A6 near 0 V shows this state.
- **Reversed supply:** Q1 and U5 block it, and about 1.4 mA flows, while the
  supply's negative is separate from the Loaf's. If they are joined, swapped
  wires short the supply through the bus ground: Q1, U5 and F2 are all in the +
  path and do not see it. Only a fuse at the supply's + helps.
- **Shorted servo lead:** the bus supply limits itself (U3). On the external supply only F2
  acts, at 10 A, against 3 A header pins: U5 has no current limit. When the rail stays under
  3 V for 0.1 s the sketch stops the pulses, but no Nano pin reaches `ESTOP_OK` or U5's
  enable, so the rail stays on. Fuse the external supply to suit the servos.
- **Clamp:** D6 starts to conduct at 10.0 to 11.1 V, for servos that push
  current back into the rail. If the buck fails with 12 V on its output, D6
  loads it until F1 opens.
- **Input spikes:** D3 on the 12 V side, D4 on the external side.

## The ground return

The servos and the logic share one ground, and NT1 joins it to the bus ground with copper:
the servo signals and U5 need that. If the external supply's negative is also joined to
the Loaf's, the servo current splits between J7's − lead and the bus. The board's own path
from the headers to J1 is about 8 mΩ. I calculated the split from the board's copper, with
12 mΩ assumed for each bus ground pin and its way back to the supply:

| Load | J7's − lead | Through the bus | J1 pin 10 |
| --- | --- | --- | --- |
| 7.5 A | 21 mΩ, 1 m of AWG18 | 4.8 A | 2.3 A |
| 7.5 A | 5 mΩ | 2.3 A | 1.1 A |
| 10 A | 21 mΩ | 6.4 A | 3.1 A, over the 3 A of the pin |
| 10 A | 5 mΩ | 3.1 A | 1.5 A |

The Nano's ground rises by 50 to 60 mV in the first case. With a separate negative no servo
current goes through the bus.

## The e-stop

The bus E-stop goes through R1, R2 (pull-down), R28 and U2 to `ESTOP_OK`. Low,
open, unplugged, or +5 V below 2.9 V all mean stop:

- U5 opens Q2 within 3 to 6 µs (TI) and the buck stops;
- Q8 lets go of Q7's gate, R25 pulls it up from the rail itself, and Q7 puts
  R17 (100 Ω) across the rail. This needs no +5 V, so it also works when the
  slice is unplugged with an external supply fitted. Q7 lets go again near
  its threshold, so the rail ends at about 2 V, up to 2.6 V;
- U6 releases the five signal lines.

| Rail falls from 8.4 V to 3 V | Time |
| --- | --- |
| nothing connected, with or without +5 V | 52 ms, or 60 ms if the buck ran before |
| one servo holding, 0.3 A | 8 ms, or about 9 ms if the buck ran before |

### No +5 V means off

U7 (TLV803S) watches the +5 V net. Below 2.93 V (2.87 to 2.99 V) its open drain
holds U2's input LOW, so U2 drives `ESTOP_OK` LOW, whatever the stop line or
D2 does, down to 1.65 V. That one signal turns off U5 and the buck and starts the discharge.

| +5 V net | What holds `ESTOP_OK` | Level |
| --- | --- | --- |
| 1.65 to 2.9 V | U2, its input held LOW by U7 | 0.7 V at most, also with D2 driven HIGH |
| 1.1 to 1.65 V | R4 (10 kΩ), assuming U2 does not drive HIGH; it is not specified here | 0.5 V with D2's 20 kΩ pull-up |
| below 1.1 V | nothing above the net's own voltage | below U5's 1.2 V turn-on |

Q8 needs 1.0 V, U5 and U3 about 1.2 V. Two limits remain in the middle row:

- R4 could not hold against an output that drives. The net can stay in this
  range: with 12 V on, no external supply and two 4.7 kΩ bus pull-ups it sits at
  1.49 V (simulated).
- D2 driven HIGH does turn the servo rail on while +5 V rises slowly: with pin 6
  LOW and a 100 ms rise, `ESTOP_OK` reaches 1.45 V and the rail 8.4 V
  (simulated). A 1 ms rise does not do it. It takes a Nano without brown-out
  reset; with the usual fuses the Nano is held in reset below 2.7 V.

The +5 V net is not at 0 V when its supply is gone (simulated):

| Feed into a dead +5 V net | Net | Servo rail |
| --- | --- | --- |
| external supply, through R13 and D5 | 0.7 V | off |
| the same, and a live bus's two 4.7 kΩ I2C pull-ups through the Nano's pins | 1.9 V | off |
| the same, and a 5 V push-pull output on INT or SYNC, 150 Ω | 4 V | follows the stop line |

R27 (1 kΩ) loads the net. Without it, and with no Nano fitted, R13 alone would
lift the net to 5.8 V and turn the servos on. In the last row the net is up and
the Nano runs from it. It takes more than 2 mA to get there: a push-pull
output, not pull-ups.

U7 lets go 0.12 to 0.28 s after +5 V is above 2.97 V, so servo power comes on
that much later at power-up. Releasing or pressing the stop has no such delay.
A dip below 2.9 V for more than about 10 µs is a stop too: the rail is off until
the delay has passed. Without USB, a bus dip below about 7.4 V causes it too,
because U1 then stops: +5 V is under 2.9 V about 2 to 3 ms later (calculated).
That also cuts an external supply. Servos on the bus supply can cause such a dip
if the 12 V supply is weak.

R28 (47 kΩ) keeps U7 from pulling down the stop line that all slices share: a
slice without +5 V loads it with 32 kΩ (R2, and R28 with R1), the others with
100 kΩ. If the line has only a 10 kΩ pull-up, three powered slices and one without
+5 V already leave 3.12 V, where a HIGH is sure from 3.33 V: they may refuse to
start, which is the safe side. A line fed through 1 kΩ has margin (4.72 V).

The leakage of U2 and U7 (5.35 µA at most) shifts U2's input by up to 0.26 V, or
to 0.78 V with pin 6 and JP5 both open, still a sure LOW. The high-impedance net
is a few millimetres long, so it needs no capacitor.

JP5 (BENCH) is for use without a backplane. It pulls U2's input to +5 V
through R26 (10 kΩ), against R1 (1 kΩ) to pin 6 and R2 (100 kΩ) to GND:

| JP5 | Pin 6 | U2's input at +5 V | with USB at 4.4 V | Slice |
| --- | --- | --- | --- | --- |
| closed | LOW, 0 V | 0.45 V | 0.40 V | stop |
| closed | LOW, 0.4 V, a transistor | 0.81 V | 0.76 V | stop |
| closed | open | 4.5 V | 4.0 V | run |
| open | open | 0 V | 0 V | stop |

U2 (Diodes 74LVC1G17) reads LOW for sure below 1.3 V and HIGH above 3.1 V with
+5 V at 4.9 to 5.1 V, and below 1.18 V and above 2.7 V at 4.4 V. Less the leakage
shift, a LOW of up to 0.55 V at pin 6 stops the slice, from a Loaf, a controller
or another slice. JP5 then feeds 0.45 mA into the line. Closed in a Loaf, it
would hold an open line high for every slice on it.

Bench use needs 12 V, or USB and an external supply. With an external supply
alone the Nano is dead and the servo rail stays off. With USB alone the Nano runs
and the servos have no power.

Power returns by itself when the stop is released, at 2.5 V/ms. Firmware must
hold its pulses until it is told to run again.

This is a single-channel stop. If Q2 fails shorted, the external supply stays
on. If U2's output sticks high, or R28 or its joint opens, both supplies can stay on, and the sketch sees no
stop. If solder joins U3's pins 2 and 3, the buck stays on. Do not use it as a rated safety function.

### The sketch checks each stop that it sees

When D2 has read a stop for one second without a break and A6 has read 3.5 V or more all that
time, the sketch reports `ERR: STOP, rail still on`. It cannot switch anything off: no Nano
pin reaches the stop.

It finds a shorted Q2, and U3's pins 2 and 3 bridged. With a supply on J7 it should also find Q5
shorted from gate to drain, as U4 then drives U3's enable (calculated roughly, not simulated).
**It cannot find U2's output stuck high, or R28 or its joint open,** as D2 reads the same signal.
Only a look at the LED and the rail with the stop pressed shows these.

| Rail in a stop | Voltage | A6 as volts, Nano at 5.1 V / 4.3 V |
| --- | --- | --- |
| a good board after 0.1 s, at most | 2.6 V, then slowly down through R18 and R19 | 2.55 / 3.02 V |
| the limit | 3.5 V on A6, or 3.57 / 3.01 V on the rail | 3.50 V |
| 4.8 V on J7, Q2 shorted, no load | 4.2 V: Q1 is off and its body diode conducts | 4.15 / 4.93 V |
| the buck runs on, U3's pins 2 and 3 bridged | 5.1 V | 5.01 / 5.94 V |

The time, simulated down to 3.5 V and 3 V on the rail:

| Good board | to 3.5 V | to 3 V |
| --- | --- | --- |
| 8.4 V | 49 ms | 57 ms |
| 9.4 V, with C26 20 % and R17 1 % high | 65 ms | 74 ms |
| 8.4 V, the same, and 4700 µF on a header | 0.48 s | 0.57 s |
| the same with 10 000 µF | 0.96 s | 1.1 s |

If the discharge through R17 fails, only R18 and R19 empty the rail, in about 10 s, and
without a servo that is reported too.

### U3's enable pin

With USB in, the stop released and the 12 V gone, `ESTOP_OK` is high while U3 has no supply. Its datasheet
allows the enable 0.3 V above the input at most, so R16 does not feed it directly. Q9 (2N7002) stands
between: its drain on R16's side, its source on U3's enable, its gate at half of U3's input (R37, R38). The
enable can only rise to the gate less Q9's threshold. R39 pulls it down.

| State | Enable (calculated) |
| --- | --- |
| 12 V gone, USB in, stop released | 0 V; nothing flows into U3 or the bus |
| running at 12 V, and at 10.8 V | 3.5 to 4.6 V, 2.9 to 4.6 V; U3 starts at 1.26 V at most |
| stop pressed | under 0.1 V, about 2 µs after `ESTOP_OK` falls |

With a high-threshold Q9 (2.5 V), U3 stops at about 7.3 V on a falling bus. The 5 V supply stops at 6.1 to
7.4 V. With a low threshold U3 runs on below that.

D3 clamps a spike on the 12 V to 24.4 V. Q9's gate is then at 12.2 V, and is rated for 20 V.

**Do not change these:**

- Q9's drain and source must not be swapped. Its body diode would then feed the enable from R16.
- R37 and R38 stay at 1 MΩ. At 100 kΩ, a short from Q9's gate to its source would lift the enable over
  U3's threshold with the stop pressed.
- Keep flux off R37, R38 and Q9's gate. 1 MΩ of dirt from the gate to GND is about the limit: a
  high-threshold Q9 then lets U3 start only at about 10.5 to 11.5 V, so perhaps not on a low
  Loaf bus. 0.1 µA of gate leakage costs 0.05 V.

I calculated each single fault at 12 V, 13.2 V and 24.4 V, with Q9's lowest and highest threshold. **The stop
acts in all of them.** U3 stops below about 1.1 V.

| Fault | Enable, stop pressed | Seen how |
| --- | --- | --- |
| none | 0.1 V | |
| R16 open; Q9's drain or source open; R37 open; R38 or R39 shorted | 0 V | no servo power from the bus |
| Q9's gate open | under 0.7 V, through the body diode | the gate floats: servo power may fail |
| **Q9 gate to source** | **0.7 V; about 0.9 V when cold** | no servo power from the bus |
| Q9 drain to source | 0.1 V | step 11 of the [power-up page](testing.md) |
| Q9 gate to drain | 0 V | step 11, not with every Q9 |
| R16 shorted; R37 shorted; R38 open; R39 open | 0.1 V | not seen, no harm by itself. With R37 shorted or R38 open a 24 V spike passes the gate's 20 V |

In three of these, Q9 drain to source, gate to drain and gate open, the enable can again be about 0.6 V above
the input when the 12 V is gone.

## 10 A in the copper

IPC-2221, outer layer, 1 oz: 10 A needs 7.2 mm for a 10 °C rise and 4.7 mm for
20 °C. Measured on this board, tracks and filled zones together:

| Cut | Copper | Rise at 10 A |
| --- | --- | --- |
| Terminal to F2, both sides | 6.0 mm | 14 °C |
| F2 to Q1 | 4.9 mm | 19 °C |
| Q1 to Q2, at the narrowest | 6.95 mm | 11 °C |
| Q2 to the headers | 6.9 mm | 11 °C |
| Header rail | 10 to 12 mm | 5 °C |
| GND return, both sides | 8 to 14 mm | 5 °C |

At Q1's source pins the path narrows to 4.25 mm for about 2.5 mm, and Q2's
source pins have a similar spot. Q1 and Q2 lose at
most 0.37 W each at 10 A, about 18 °C, with no heatsink.

When F2 blows on a hard short, it lets 122 A²s through (typical). That warms the narrowest spot on the way to
the servos, about 4 mm, by about 35 °C (calculated, no cooling). If D4 itself is the short, its copper is
1.8 mm wide and gets about 230 °C hotter for a moment, and does not melt.

## Heat in the buck

U3's exposed pad has eight 0.3 mm vias to the ground copper on the bottom, and
fifteen more vias stand right beside it. TI asks for twelve 0.25 mm vias under
the pad. The calculation below has all 23 in it.

I calculated the board's temperature from its own copper, two layers of 1 oz,
in 0.5 mm cells. The result is 42 to 49 °C/W from the junction to the air
around the board, for 10 and 6 W/m²K on each face (open air, and still air in
a case). TI's 42.9 °C/W is for a 4-layer test board and does not apply.

With U3's highest resistances at 6.1 V out, and the losses of Q3, L2, F1 and U1
included:

| Load | U3 loses | Junction above the air at the board | At 40 °C air |
| --- | --- | --- | --- |
| 3 A | 1.45 W | 71 to 87 °C | 111 to 127 °C |
| 2 A | 0.70 W | 34 to 41 °C | 74 to 81 °C |

The limit is 125 °C, so 3 A can pass it in still air, and the air inside a
closed case is warmer than the room. The rating is therefore 2 A until U3's
temperature is measured on the bench.

## Plugging the external supply in while the buck runs

Q2 is already on then, so the ramp does not apply. The simulation gives:

| Lead | Peak | I²t | Energy in Q1 |
| --- | --- | --- | --- |
| 1 m of wire (1 µH, 30 mΩ) | 30 A | 0.04 A²s | 0.15 mJ |
| short and thick (0.2 µH, 6 mΩ) | 59 A | 0.06 A²s | 0.16 mJ |

It is over in about 0.1 ms. Q1 is conducting, not switching, with under 1 V
across it, and is rated for 400 A pulses. F2 needs about 122 A²s to blow.
Neither part is stressed. The spark is at the terminal.

## The simulation

`python3 hardware/sim/check.py` (needs `kicad-cli` and `ngspice` on PATH)
compares the bench with the schematic, then runs 34 cases: external start, buck
start, power-up with the external supply first, stop with and without load,
loss of +5 V and a dip in it, three hot-plugs, overvoltage, a weak supply, a
supply that drops to 0 V, an opened lead, a reversed supply, the 6.1 V setting,
an open pin 6, and JP5 closed with pin 6 LOW, going LOW, open, and with only an
external supply. Three more have a dead +5 V net, an external supply and the
stop line HIGH, one loses +5 V while running, one feeds the net from the bus,
three pull or drive D2 HIGH against a LOW on pin 6, two run on USB at 4.4 V,
and one stops a holding servo after the buck has run. In the last two the 12 V goes
while USB is in, and the stop acts on the buck.

The LM74800 and the parts are simplified from their datasheets, since TI's
LM74800 model is encrypted. The buck is an averaged model: soft start, 3.5 A
limit, no switching. TI's LMR33630 model loads in ngspice but does not start
switching, so these stay open until a bench test:

- ripple and loop stability of the buck with 470 µF on the rail (0.58 mF in
  all; TI allows ten times the design value, here 0.88 mF);
- hiccup and overload behaviour.
