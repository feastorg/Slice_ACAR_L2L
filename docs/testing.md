---
title: "Testing"
description: "First power-up and results."
---

# Testing

The board is not built, so nothing has been measured. Values marked "calculated" are mine. If a step
fails, switch off, do what it says, and repeat it before you go on.

- **You need** a Nano with the test sketch; a bench supply for 12 V with a current limit and an output
  switch; a meter; an oscilloscope; three plug wires for the bus socket J2; 1 kΩ on two clip leads, the
  **stop lead**;  a female-female jumper wire; and from step 11 on the two Atlas carriers, their standoffs
  and five-wire cables (README, "Mechanical"), two EZO circuits that are still in UART mode at 9600 as
  they are delivered, their SMA probes, and each probe's calibration solution in its own beaker.
- **The test sketch** is in `firmware/`. Load it with the Nano on the desk, from the repo's root:
  `pio run -d firmware -t upload`, then `pio device monitor -d firmware`, 115200 baud. Opening the monitor
  usually resets the Nano, and a second later the sketch prints
  `Slice_ACAR_L2L test sketch, CH1: 1, 2, off, on, d2, loop`. The monitor does not show what you type. A
  line ends with Enter, whatever the monitor sends for it.
  - `1` and `2` choose the channel, the only one that is heard and written to. After every reset it is 1.
    The sketch answers `CH1` or `CH2`.
  - `off` makes that channel's OFF pin (D5 or D6) an output LOW, which switches its carrier and EZO off.
    `on` makes it an input again, and the carrier is on. Both are also on after every reset. The answer is
    `CH1 off` or `CH1 on`.
  - `d2` prints the e-stop input, `D2=0` or `D2=1`, where 0 is stop.
  - `loop` sets the channel's transmit pin LOW, then HIGH, and prints its receive pin each time, such as
    `CH1 D8=0 1` or `CH2 D10=0 1`.
  - Every other line goes to the channel's EZO, and the sketch shows it as `CH1> C,0`. What that EZO sends
    is printed. `not sent, type it again` means over 40 characters, or one that no command has, such as a
    backspace.
  - Type one line and wait for the answer. A character can get lost when both sides talk at once, above
    all in pasted text or from a monitor that sends whole lines. **Before `Cal`, `Factory`, `I2C` or
    `Baud` send `C,0` and wait for `*OK`:** then the EZO is silent. It keeps what a cut line did: `Cal,?`
    cut to `Cal` calibrates a dissolved oxygen EZO. If the line behind the `>` is not what you typed, do
    the whole calibration again. `C,1` starts the readings again. After `I2C` or `Baud` the sketch no
    longer hears the EZO. Look at the `CH1>` or `CH2>` too: after every reset the channel is 1.
  - D1 is blue for a second after a reset, then red while D2 is 0 and green while it is 1. **Without the
    stop lead red and `D2=0` are right.** On the desk D2 and the receive pins are not connected, so any D2
    is right.
  - It has not run on a board.
- **What can hurt.** This board has no dangerous voltage. The board can be destroyed: nothing protects U1
  against reversed polarity, and 12 V on a signal pin destroys the Nano. A carrier cable turned round puts
  the supply on a data pin. Plug wires into J2 only with everything off.
- **"Switch off"** means: take the USB cable out, switch the 12 V off, and wait until +5V reads under 0.5
  V. **If something smokes or gets hot: the 12 V first, at the supply's output switch, then USB.**
- **Where to clip.** Ground is pin 3 of J3 or of J4. Oscilloscope ground only there. **Never on a
  carrier's SMA jack:** its shell belongs to the isolated side, and an oscilloscope's ground there would
  join probe and earth. "+12V" is the bare pad of D2, which is not fitted, nearer the bus socket J2, "+5V"
  the Nano's 5V pin (with the Nano out: the 4th hole from the end away from "USB", on the side away from
  the bus socket), "+3V3" the end of C6 away from C5. Pin 1 of J3 and of J4 is the end at the word `VCC`.
  With the cables on, measure at C10 (channel 1) and C13 (channel 2): the end nearer `CH1` or `CH2` is
  ground, the other end is pin 1.
- **The two channels:** J3, SW1, R1, U3 are channel 1. J4, SW2, R2, U4 are channel 2.

## Before power

1. **Look.** Lay the board on something that does not conduct, with the Nano, the carriers and their
   cables off. D2, C14 and C15 stay empty. U2: the wide tab away from the bus edge. JP1 to JP4 are
   bridged. The sliders of SW1 and SW2 stand at the ends marked `5V UART`.
2. **Measure,** meter on ohms. A climbing reading can take a minute.

   | Red lead | Black lead | Good | If not |
   | --- | --- | --- | --- |
   | +12V | GND | climbs above 10 kΩ | near 0: a short, or C1 |
   | +5V (socket, 5V) | GND | climbs above 1 kΩ | near 0: a short near U1, L1, D1 or U2 |
   | +3V3 | GND | climbs above 1 kΩ | near 0: a short near U2, C6 or J1 |
   | +5V | +3V3 | climbs above 1 kΩ | near 0: a bridge at U2, SW1 or SW2 |
   | U1 pin 1 (back, at `*`), on the pin itself | +5V | under 1 Ω | open: solder it. Without it +5V follows the 12 V and destroys D1 and U2 to U5 |
   | J3 and J4: pins 2, 4 and 5, one by one | their pin 3 | above 1 kΩ | near 0: a bridge at the header or at U3, U4 |

## First power

A plug wire from the supply's minus in J2 pin 1 ("GND", at the end toward SW2), one from its plus in J2
pin 2 ("12V"), **limit 0.2 A**. Check the polarity at the wire ends with the meter first. Pin 3, beside
the plus, is the bus clock SCL: 12 V must not touch it. Use the output switch, not a live plug.

3. Nano out. Set 6 V and switch on: +5V stays near 0 V. Raise it slowly to 12 V: +5V comes at 7.1 to 8.1 V
   and reads 4.95 to 5.10 V, +3V3 reads 3.2 to 3.4 V, pin 1 of J3 and of J4 reads the same as +5V, and
   under 0.05 A flows. Lower the supply: +5V goes at 6.1 to 7.4 V.
   - +5V above 5.2 V: the 12 V off at once, then check U1's pin 1. From 5.1 to 5.2 V: write it down and go
     on. Supply at its limit: back to step 2.
   - +5V missing, or at other voltages: check R5, R6, U1 and L1. +3V3 wrong: check U2 before anything goes
     on J1, J3 or J4. Pin 1 wrong: that channel's switch.
4. **The `3V3 I2C` end, channel 1.** Switch off, slide SW1 there, switch on: J3 pin 1 reads 3.2 to 3.4 V,
   and the end of R1 nearer U3 reads 0 V. Now the stop lead from J3 pin 1 to J3 pin 4: JP2 (SDA) reads 3.2
   to 3.4 V, and JP1 (SCL) does not. Move it to J3 pin 5: now JP1 reads 3.2 to 3.4 V, and JP2 does not.
   Then the `5V UART` end: switch off, slide SW1 back, switch on. J3 pin 1 and the same end of R1 read the
   same as +5V, and with the stop lead from pin 1 to pin 4, then to pin 5, JP1 and JP2 both stay under 0.5
   V. This is what keeps a 5 V carrier off the bus.
   - J3 pin 1 at 5 V in `3V3 I2C`: SW1's marks or joints are wrong. Never plug a carrier in there. JP1 and
     JP2 changed over, or neither: check U3. One of them rises in `5V UART`: check U3 and R1.
5. **The same for channel 2:** SW2, J4, R2 (its end nearer U4) and U4, with JP1 and JP2 again. Then switch
   off and take the stop lead off. Both switches stay at `5V UART` for the rest of the page.

## USB and 12 V together

6. Put the Nano in, its USB socket over the word "USB". No Loaf, limit 0.3 A. USB in, 12 V off: +5V reads
   4.3 to 4.9 V (calculated), and +12V about 4 V, or less with the supply connected. D1 is blue for a
   second, then red, as the stop line is open.
   - +5V outside 4 to 5.3 V: USB out, back to step 2. D1 dark: check D1, and that the test sketch is
     loaded.
7. Oscilloscope on +5V, single shot, trigger at 5.3 V. Switch the 12 V on with USB in: the peak stays
   under 5.5 V, and +5V then reads 4.95 to 5.10 V. This once: normally the 12 V comes first. Switch the 12
   V off, wait 10 s, and repeat with the trigger halfway between the two readings of +5V: it must fire, or
   the first result proves nothing.
   - Above 5.5 V: check R5 and R6, and until then never have USB and 12 V on together.

## Functions, without the carriers

From here on: 12 V on first, then USB.

8. **The data paths.** `1`, `loop` prints `CH1 D8=1 1`, from the pull-up that `SoftwareSerial` puts on the
   receive pin. `2`, `loop` prints `CH2 D10=1 1`. Switch off, join J3 pins 4 and 5 with the jumper wire,
   switch on: `1`, `loop` prints `CH1 D8=0 1`; `2`, `loop` still `CH2 D10=1 1`. Switch off, move the wire
   to J4 pins 4 and 5: now channel 2 prints `CH2 D10=0 1`, and channel 1 `CH1 D8=1 1`. If not: check U3,
   R1 and SW1, or U4, R2 and SW2. In both cases switch off and take the wire off.

## E-stop

This Slice drives nothing on a stop: the EZOs go on measuring. It must read the line.

9. Nothing in J2 pin 6 ("ESTOP"): `d2` prints `D2=0`, which is stop, and D1 is red. Switch off, put the
   third plug wire in pin 6, clip the stop lead's 1 kΩ from it to the Nano's 5V pin, and check that it
   touches nothing else. Never leave the 1 kΩ out. Switch on: the wire reads about 4.9 V, `d2` prints
   `D2=1`, and D1 is green.
    - Always 0: check R3, R7 and U5. Always 1: check R4 and U5. In both cases switch off and take the stop
      lead and its wire off before you go on.
10. **On a Loaf** with its e-stop wired and no other Slice in it. Switch off and take the supply's wires
    out of J2. Seat the Slice with the Loaf off. Loaf on, then USB. Stop released: `d2` prints `D2=1`, D1
    green. Pressed: `D2=0`, red. Released: `D2=1`, green. USB out **first**, then the Loaf off, and the
    Slice out. Then back on the bench supply: plug wires as under First power, polarity checked with the
    meter again, limit 0.3 A.
    - Wrong only here: check the Slice's seat and the Loaf's e-stop.

## The carriers

11. **On the desk,** each carrier alone, no EZO, no cable, meter on ohms, your fingers on one tip at most:
    from the carrier's GND pin to the SMA jack's shell, and to the socket hole that takes the EZO's GND
    pin, no reading, above 20 MΩ. Then from the ring of each mounting hole to the shell, to that socket
    hole, and to the GND pin: write down which it joins, if any. Atlas's datasheet does not say. A ring
    that joins the shell or that hole puts its standoff and screws on the probe's side: no clip, no
    earthed metal and no metal part of a case may touch them. If one ring joins the shell or that hole and
    another the GND pin, nothing metal may join those two standoffs, or the isolation is gone. If one ring
    joins both, do not use the carrier.
    - A reading in the first test: the carrier isolates nothing. Do not use it.
12. **The cables.** Everything off. Before the cables go on: switch on, note the supply's current, switch
    off. Both carriers on their standoffs, `SMA` toward the `SMA` on the board. Cables on. Before power,
    with the meter, for each, from the header's joints on the back of the board to the joints on the
    carrier: pin 1 of J3 or J4 to the carrier's VCC, pin 2 to OFF, pin 3 to GND, pin 4 to TX, pin 5 to RX,
    each under 1 Ω. Turned round: turn it. From one SMA shell to the other: no reading, above 20 MΩ. Do
    not unplug the cables again.
13. **Without an EZO.** Switch on: the two carriers together take about 16 mA more at 12 V (calculated
    from 15 mA each at 5 V). Pin 1 of both channels reads within 0.1 V of +5V.
    - Much more current: switch off, and check the cables again.
14. **With the EZOs,** limit 0.3 A. Switch off, plug them in the way their own pin names say, no probes.
    Switch on: their LEDs are green, blinking cyan at each reading. `1`, then `C,0`: the EZO answers
    `*OK`, and its readings stop. Then `i`: it answers `?i`, its type and a version, then `*OK`. `Status`
    ends in its own supply, about 3.9 V, which the carrier makes. The same with `2`: the other type
    answers. The 12 V current is 45 to 90 mA higher than without the carriers (calculated from 53 to 82 mA
    at 5 V for each).
    - `*ER`: it did not understand the line behind the `>`: type it again. LED blue: it is in I2C mode.
      Change it back as its datasheet says ("Change to UART mode"). No answer: the channel's switch, and
      TX and RX of its cable. LED dark: `on`.
    - `off`: that LED goes dark, the other stays. `on`: `*RE`, and it answers again.
15. **An hour in the case,** both EZOs in, `C,1` on both: the chosen channel prints a reading every second
    and never stops; change over now and then. Note +5V and the supply's current at the start and the end:
    +5V moves by less than 0.1 V, the current by less than 10 mA. Nothing is too hot to touch. If it
    stops: note when, whether the Nano restarted (the sketch's first line comes again), and feel U1.

## Probes

16. Switch off, plug each probe into its own carrier's SMA jack, and stand each in its calibration
    solution, in its own beaker. Switch on: both readings settle (`1` and `2` change over), near the
    solutions' values (an EZO without calibration can be off; calibrate as its datasheet says, with `C,0`
    first). Note the supply's current again: conductivity takes more in water than any figure I have.
    - One does not move between two solutions: the probe, its plug, or the EZO's type. C10 or C13 under
      4.8 V: switch off, and check that switch's joints.

**A board that passes this page is still not ready for** the `3V3 I2C` ends with a host: that needs a 3.3
V bus and each EZO set to I2C with its own address (README, "Modes"). The test sketch does not talk to the
bus, so nothing there can read the EZOs in `5V UART` either. J1, INT and SYNC have not been tested, and
nobody has tried the closed case with mated probe plugs. Steps 11 and 12 show that nothing leaks at a few
volts, not that the isolation holds a surge.

## Results

| What | Expected | Read | Date |
| --- | --- | --- | --- |
| Board number, sketch, EZO types and versions, carriers | | | |
| 3: +5V comes, reads, goes | 7.1 to 8.1 V, 4.95 to 5.10 V, 6.1 to 7.4 V | | |
| 3: +3V3 | 3.2 to 3.4 V | | |
| 7: peak on +5V | under 5.5 V | | |
| 11: what the mounting holes join, carrier 1 / 2 | | | |
| 13: current for the two carriers alone | about 16 mA at 12 V | | |
| 14: current with the EZOs | 45 to 90 mA at 12 V | | |
| 16: readings, and current in water | | | |
| 4, 5, 8, 9, 10, 12 and 15: as written | yes | | |
