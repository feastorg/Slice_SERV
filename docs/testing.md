---
title: "Testing"
description: "First power-up and results."
---

# Testing

The board is not built, so nothing has been measured. If a step fails, switch off, do what it says, and
repeat it before you go on. Commands and messages: [README](../README.md#use). Thresholds: [servo
supply](servo-supply.md).

- **You need** a Nano with the sketch of `firmware/SERV.ino`, which has not run on a board yet (load it with
  the Nano on the desk; if the upload fails, see Watchdog in the README); a bench supply for 12 V and 2 A,
  and a second one for up to 11 V, whose minus is separate from the first; a meter; an oscilloscope; 1 kΩ on
  two clip leads with a switch, the **stop lead**; three of the Loaf page's 8.2 Ω, 50 W resistors on a metal
  plate; one small servo rated for 5 V, its arm off; F2's fuse, 10 A MINI, red; an infrared camera or a
  thermocouple.
- **What can hurt:** a servo may twitch when it gets power, **also each time the stop is released, because
  the servo power comes back by itself,** and moves at full speed at the first command: fingers, hair and
  cables out of its way. With USB in, the servo power also comes back by itself when a lost 12 V returns.
  The 8.2 Ω and their plate burn fingers. C26 can burst if it is reversed. Wear safety glasses.
- **Ground** is J1 pins 1, 5 and 10, the servo headers' GND pins, and J7's −. The oscilloscope's ground goes
  only there. The computer earths it through USB. "+5V" is the Nano's 5V pin, "the rail" is the middle pin
  of a servo header, marked "+".
- **"Switch off"** means: send `OFF`, stop lead open, USB out, then the 12 V and the second supply off. Wait
  until the rail reads under 1 V, about 10 s (calculated).
- **If a servo jams or runs wild: open the stop lead** (in the Loaf: press the stop). The hardware cuts the
  servo power at once.
- **If something smokes or gets hot: both supplies off at their output switches, then USB.**

## Before power

1. **Look.** Lay the board on something that does not conduct, Nano out. C26: long lead in the pad at its
   "+". D3 and D6: their bands as on the silkscreen. D7, on the back: its band faces C1. JP5 ("BENCH") and
   JP6 ("6V: CLOSE") are open, and JP5 stays open. Press F2's fuse into its holder until it stops: 10 A
   and no other.
2. **Measure,** meter on ohms, F2's fuse in: without it the J7 rows prove nothing. A climbing reading can take a
   minute.

   | Red lead | Black lead | Good | If not |
   | --- | --- | --- | --- |
   | J1 pin 2 (12V) | GND | climbs above 10 kΩ | near 0: a short, or D3 reversed. Under 10 kΩ, but not near 0: a short behind D7, see the next row |
   | D7's band end (back) | GND | climbs above 10 kΩ | near 0: a short at C1 or U1 |
   | +5V (socket, 5V) | GND | about 1 kΩ (R27) | near 0: a short near U1, L1 or D1 |
   | U1 pin 1 (back, at `*`), on the pin itself | +5V | under 1 Ω | open: solder it. Without it +5V follows the 12 V |
   | The rail | GND | above 90 Ω (R17 may count) | near 0: a short, or D6 reversed. A reversed C26 does not show here |
   | J7 + (the corner) | D4's end nearer F2 | under 1 Ω | open: measure the two test points on the fuse's top. Under 1 Ω there: it is not seated, or the holder is not soldered. Open there: it is blown |
   | J7 + (the corner) | GND | climbs above 10 kΩ | near 0: a short, or D4. Take the fuse out: if it goes away, look at D4 and under the holder |
   | J7 +, then again with the leads swapped | the rail | above 10 kΩ both ways | near 0: Q1 or Q2 is shorted, and the stop could not cut an external supply |

## First power

Supply minus to J1 pin 1 ("GND", the end toward F1), plus to J1 pin 2 ("12V"), **limit 0.2 A**. Check the
polarity at the wire ends first. Pin 3, beside the plus, is the bus clock: 12 V must not touch it. J2 to J7
are empty.

3. Nano out, stop lead not connected. Set 6 V and switch on: +5V stays near 0 V. Raise it slowly to 12 V:
   +5V comes at 7.1 to 8.1 V and reads 4.95 to 5.10 V, under 0.05 A flows, and the rail stays at 0 V. Lower
   it: +5V goes at 6.1 to 7.4 V.
   - +5V above 5.2 V: off at once, then check U1's pin 1. +5V missing, or at other voltages: D7, R35, R36,
     U1 and L1.
   - The rail is not at 0 V: the stop does not work. Check U2, R28, R2, and U3's
     pins 2 and 3.
4. **The hardware stop, without firmware.** Switch off. Clip the stop lead, open, from the socket's 5V
   through its 1 kΩ to J1 pin 6 ("ESTOP"), and check that it touches no other pin. Set 12 V, switch on, and
   close it: the rail comes up to 4.95 to 5.30 V (calculated). Open it: the rail falls under 3 V at once,
   and ends under 2.6 V. The opening proves nothing if the rail did not come up.
   - No rail: check F1, U3, L2, Q3, Q5, Q6, Q9, R16 and R37 to R39. Another voltage: R6, R7. The rail comes
     and goes: raise the limit to 0.5 A. **The rail stays up when the lead is open: go no further.** Check U2,
     R28, R2, and U3's pins 2 and 3.

## USB and 12 V together

5. Switch off and put the Nano in, its USB socket over the word "USB", with the stop lead off. USB in, 12 V
   off: +5V reads 4.3 to 4.9 V (calculated), and the LED is red after a second. Oscilloscope on +5V, single
   shot, trigger at 5.3 V. Limit 0.5 A, switch the 12 V on: the peak stays under 5.5 V. Switch it off, wait
   10 s, and repeat with the trigger halfway between the two readings of +5V: it must fire, or the first
   result proves nothing.
   - Above 5.5 V: check R35 and R36, and until then never have USB and 12 V on together. LED dark: check D1.
   - **USB must not reach the 12 V.** J2 to J7 empty. USB out, and take both 12 V wires off at the supply:
     they stay in J1. Clip the stop lead's 1 kΩ, closed, between their free ends. USB in, wait 2 s, at room
     temperature: under 0.5 V between the ends, while +5V reads 4.3 to 4.9 V. About 4 V: D7 is shorted or
     bridged, and you go no further. In between: D7 is warm or leaks too much, so let it cool and measure
     again. Without the 1 kΩ more than 0.5 V is no fault.
   - In both cases USB out, the 1 kΩ off, and the wires back on the supply, plus and minus checked.

## Functions

From here on: 12 V on first, then USB. Serial at 115200, with a line end. Opening the port usually resets
the Nano: the pulses stop and the limits go back. A green LED means "no stop, no fault". I2C is not tested:
the sketch does not use it.

6. Switch off, and clip the stop lead on again, **open**, from the Nano's 5V pin to J1 pin 6 as in step 4.
   GND is two pins from 5V. Headers empty. Switch on: once a second `ST estop:1 us:0,0,0,0,0 rail:… ext:0`
   comes, with the rail under 2.6 V. `SET 1 1500` answers `ERR: ESTOP`. Close the stop lead: LED green,
   `estop:0`, and `rail:` within 0.2 V of the meter.
   - `estop:0` with the lead open: check U2, R28, R2 and R3.
7. **Pulses.** `SET 1 1500`, and so on to `SET 5 1500`. The oscilloscope shows, at the "SIG" pin of J2 to
   J6, 1.5 ms pulses of about 5 V, 50 a second. `SET 1 1000` gives 1.0 ms, `SET 1 2000` 2.0 ms. `SET 1 2100`
   answers `ERR: outside LIMIT`. `OFF`: all stop.
   - A header without pulses: check U6 and its resistor, R20 to R24.
8. **A servo.** Switch off. The servo on J2, its ground wire (brown or black) at "GND", the board's edge.
   The plug must cover all three pins: one pin to the side is not protected. Limit 1 A. Switch on, stop lead
   closed: it may twitch, and then stays. `SET 1 1500`: it goes to the middle. `SET 1 1200` and `SET 1 1800`
   move it both ways. The rail stays above 4.8 V.
   - `ERR: RAIL`, or the 12 V supply at its limit: a jammed servo, or C26.

## E-stop

9. **Pressed,** the servo held by `SET 1 1500`: open the stop lead. The rail falls under 3 V, the servo goes
   limp, the LED is red, and `us:` is all 0. What a servo holds up will drop. Hold it for 2 s: no
   `ERR: STOP`, and the LED stays red without a blink.
   - `ERR: STOP, rail still on`: switch off and do not use the board. Check for a bridge between U3's
     pins 2 and 3. With a supply on J7 also Q2 and Q5.
   - The LED does not turn red, or the rail stays up without a message: switch off and do not use the
     board. Check U2, R28, R2 and R3. **The sketch cannot report this one.**
10. **Released:** close it. **The rail comes back by itself,** and the servo may twitch, but it gets no
    pulse and does not move to 1500 until you send a new `SET`. That is how the board is made.
    - It moves to its old place by itself: do not use the board. The sketch is at fault.
11. **The 12 V fails,** the servo held by `SET 1 1500`. Switch only the 12 V supply off, USB stays in: the
    rail falls, the servo goes limp, `ERR: RAIL, pulses off` comes, and the LED is amber. Wait until J1 pin 2
    is under 1 V, but no longer than a minute, then measure R39's end nearer C10 against GND: under 0.1 V.
    Then switch the 12 V on again: **the rail comes back by itself,** and the servo may twitch, but it does not
    move to 1500 until you send a new `SET`.
    - The rail stays above 3 V: switch off, and repeat the D7 test of step 5.
    - 0.3 V or more at R39, or J1 pin 2 stays over 1 V: Q9 is shorted. The stop still works, but USB feeds
      U3: change Q9.
12. **On a Loaf** with its e-stop wired, and no other Slice in it. Switch off, take the supply wires and the
    stop lead off. JP5 is open. Seat the Slice with the Loaf off and its stop pressed. Loaf on, then USB:
    LED red, rail under 2.6 V. Release: LED green, 5 V. Press: the rail falls. USB out **first**, then the
    Loaf off.
    - LED not red with the stop pressed: look at JP5.

## At its limits

Back on the bench, everything off. The supply on J1 as before, its polarity checked with the meter again,
the stop lead clipped on again as in step 6, the servo off. One 8.2 Ω each on J4, J5 and J6, between "+" and
"GND", with the plate away from the board.

13. **Heat, 1.9 A from the bus.** Limit 2 A, switch on, stop lead closed: the rail stays above 4.9 V, and
    the supply shows about 0.9 A (calculated), or a resistor has no contact. 30 minutes, or until nothing
    rises by more than 1 °C in 5 minutes. Stay beside it. **Stop lead open at 90 °C on U3, L2 or Q3.** I
    expect U3 34 to 41 °C above the air (calculated, inside the chip). Q3's tab and L2 carry the full
    current: insulate a thermocouple with tape.
    - Write U3's temperature down: the 2 A rating waits for it.
14. **The second supply.** Switch off. Check that its minus reads open to the first one's minus and to
    earth. Minus to J7 "−", the screw nearer the headers, first, then plus to J7 "+", the corner. Set 6.0 V,
    limit 3 A. Switch on: `ext:1`, and the rail follows J7, less than 0.1 V under it, at 2.2 A. The 12 V
    supply falls under 0.1 A. **Open the stop lead: the rail falls under 3 V at once, with 6 V still on J7.**
    Close it: the rail comes back. Switch the second supply off: `ext:0`, and the rail is back at 5 V.
    - The rail stays at 5 V with 6 V on J7: check F2, U5, Q1 and Q2.
    - The rail stays up with the lead open: go no further. Check Q2, U5 and Q5.
15. **Its over-voltage cut-off.** Switch off, and take the three 8.2 Ω off. Limit 0.2 A, both supplies on.
    Raise the second one slowly from 6 V: the rail follows, and somewhere from 9.4 to 10.3 V it lets go and
    sinks, under 3 V within about 15 s (calculated). **Stop at 10.5 V.** Lower it: the rail comes back at
    9.4 to 8.6 V.
    - It passes 10.5 V: off at once. Check R10, R11 and U5. A servo would get the full voltage.
    - Once, the sketch's own check. Switch off, and leave the stop lead open all the time. Take the plus off
      J7, the minus stays. Set the second supply to 5.0 V, limit 0.2 A, and switch its output off. Only then
      put its plus on the "+" of J3, with a socket wire. Switch on, the second supply too: `rail:` reads about
      5, and within about two seconds of the sketch's start `ERR: STOP, rail still on` comes, with the LED red
      and amber in turn. Here that is the good result, as the supply feeds the rail behind the stop. It
      is behind F2 too: only the 0.2 A limit protects it. No message: check R18, R19 and the
      sketch. Switch off, and take the plus off J3.
    - In every case minus last: with everything switched off, first the plus off J7 or J3, then the minus.

**If you have an electronic load** for 20 W, it can replace the three 8.2 Ω, in constant current. Connect it
with everything off, plus to a header's "+", minus to its "GND". Keep it at 0 A until the rail is up, and go
back to 0 A after every stop, as the rail returns by itself. Then go up slowly to 2 A, on one header (3 A at
most). The readings stay the same.

**A board that passes this page is still not ready for** more than 2 A from the bus, more than 3 A from J7,
a shorted servo lead, JP6 closed, an external supply that shares its minus with the Loaf, or a load that may
not drop when power goes.

## Results

| What | Expected | Read | Date |
| --- | --- | --- | --- |
| Board number, sketch commit, instruments | | | |
| 3: +5V comes, reads, goes | 7.1 to 8.1 V, 4.95 to 5.10 V, 6.1 to 7.4 V | | |
| 4: the rail, stop released and open | 4.95 to 5.30 V, under 2.6 V | | |
| 5: the 12 V wires on USB alone, 1 kΩ | under 0.5 V | | |
| 5: peak on +5V | under 5.5 V | | |
| 11: R39, the 12 V off and USB in | under 0.1 V | | |
| 13: U3, L2, Q3 at 1.9 A, and the air | under 90 °C | | |
| 14: J7 to rail at 2.2 A | under 0.1 V | | |
| 15: cut-off, and back | 9.4 to 10.3 V, 9.4 to 8.6 V | | |
| 15: `ERR: STOP` with 5 V on J3 | yes | | |
| 6 to 12: as written | yes | | |
