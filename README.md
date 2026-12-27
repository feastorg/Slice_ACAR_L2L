# 2-Channel Atlas EZO Carrier (ACAR_L2L)

A BREAD Slice that carries two Atlas Scientific EZO circuits, each on an
Atlas Electrically Isolated EZO Carrier Board Gen 2. Any EZO circuit the
carrier supports fits a channel: pH, ORP, dissolved oxygen, conductivity,
RTD temperature and others, but not the EZO Embedded Flow Meter Totalizer. The carrier provides the galvanic isolation
and the probe's SMA connector.

The two-channel board is the L format, with the r2 Nano template's bus
block. A one-channel S version is Slice_ACAR_S2L. Both grew out of the
2022 pH and dissolved-oxygen board, Slice_PHDO.

**Board:** L, 100 × 145 mm · **MCU:** Arduino Nano, socketed ·
**Generation:** G3 · details in [`slice.yaml`](slice.yaml)

**Site:** [schematic, board renders, fab outputs and case](https://feastorg.github.io/hardware/Slice_ACAR_L2L/)

## Connections

| Ref | Label on the board | What it carries |
| --- | --- | --- |
| J3 | `CH1`, `VCC` at pin 1 | Carrier 1 cable: pin 1 VCC (3.3 V or 5 V, set by SW1), 2 OFF, 3 GND, 4 TX/SDA, 5 RX/SCL |
| J1 | `3V3 SUPPLY, 5V BUS LINES` | 3.3 V supply, untranslated bus lines (JST SH, 4 pin): pin 1 GND, 2 +3V3, 3 SDA, 4 SCL, on the slot bus I2C |
| J4 | `CH2`, `VCC` at pin 1 | Carrier 2 cable: as J3, with VCC set by SW2 |

J1 has the Qwiic plug, and its supply pin is 3.3 V, but SDA and SCL are the slot
bus lines with no translation, at 5 V on every Loaf. **Do not plug a 3.3 V device
into it:** its SDA and SCL would be at 5 V. SW1 and SW2 do not change that.

On J3 and J4, pin 1 (VCC) is the end of the header nearer the bus edge. **Check
pin 1 to VCC before power:** the plug has no key, and a cable turned round puts
the supply on RX/SCL.

**Stack bus dead after fitting a carrier? Check its cable first.** In `3V3 I2C` a cable
turned round puts the carrier's supply pin on the slot's SCL, so the whole stack can
go silent. In `5V UART`, once firmware holds TX HIGH, it makes the Nano's D7 (or D9)
supply the carrier: 53 to 82 mA from a pin rated 40 mA.

The probes plug into each carrier's own SMA jack, not into the Slice;
see Mechanical.

## Nano pin map

| Nano pin | Net | Use |
| --- | --- | --- |
| D2 | E_STOP | E-stop input, LOW = stop, through the buffer U5 |
| D3 | INT | slot bus |
| D4 | SYNC | slot bus |
| A4 / A5 | I2C_DAT / I2C_CLK | slot bus I2C |
| D5 | CH1_OFF | channel 1 carrier OFF |
| D6 | CH2_OFF | channel 2 carrier OFF |
| D7 | CH1_TX | Nano TX to channel 1 carrier RX (proxy) |
| D8 | CH1_RX | channel 1 carrier TX to Nano RX (proxy) |
| D9 | CH2_TX | Nano TX to channel 2 carrier RX (proxy) |
| D10 | CH2_RX | channel 2 carrier TX to Nano RX (proxy) |
| D12 | LED | WS2812B-4020 status LED (side-emitting, through the -A wall) |

D5 to D10 keep the 2022 board's pin choices. The status LED, on D5 in the
Slice template, moves to D12.

E-stop: the bus line reaches the buffer U5 (74LVC1G17) through R3 (1k), and U5 drives
D2 through R7 (1k). R4 (100k) pulls U5's input to GND, so an open, unplugged or
unseated line reads LOW, which is stop. There is no pull-up in hardware.
See [Firmware](#firmware) before you load a sketch.

OFF has no pull-up on this board; the carrier pulls it up itself. Drive it
open-drain: output LOW turns the carrier and its EZO off, input (high
impedance) turns them on. Do not drive it high: a 5 V high would reach a
3.3 V carrier in direct mode.

**Do not use bread-slice-core's `StatusLed` on this board.** It drives D5, which here
is CH1_OFF: LOW at start switches channel 1's carrier and its EZO off, and the EZO is gone
from the bus as if it were broken. Each colour change then puts 5 V pulses on that line, which must
never be driven high. The status LED is on D12 and stays dark.
Use `bsc::StatusLedOn<12>`, in bread-slice-core from 0.2.2 on, as the test sketch does.

## Status

- Built: not yet built. The silkscreen title reads "G3 r1 11-2026".
- Hand parts: A1 (Arduino A000005), D1, J2 (Sullins PPTC101LGBN-RC), J3, J4, SW1, SW2
  (C&K JS202011CQN) and U2 (AP7361C-33E).
- Assembly: snap the JLC panel's rails off and sand the edge before soldering the
  hand parts.
- Tested: no bench records.
- Known issues: [#7](https://github.com/feastorg/Slice_ACAR_L2L/issues/7)
  (the core's two buck jogs, left after core v1) and
  [#4](https://github.com/feastorg/Slice_ACAR_L2L/issues/4) (move the
  mode switch to the front edge if it fits).

## Use

The 5 V buck starts at about 7.6 V on the bus (8.1 V at most) and stops at about 6.7 V (7.4 V at
most), so it stays off while only USB feeds the Slice. USB still puts about 4 V on the bus of an
unpowered Loaf: do not plug USB into a Slice there. Unplug it before you switch the Loaf off: other
Slices may lack this protection.

### Modes

Each channel has a slide switch with two positions. The one switch sets
both the carrier's supply and where its two data lines go.

| Switch end (silk) | Carrier supply | Carrier TX/SDA, RX/SCL go to | Who talks to the EZO |
| --- | --- | --- | --- |
| 3V3 I2C (pins 1, 6): direct | 3.3 V | the slot bus SDA and SCL | the host (Loaf controller), over I2C |
| 5V UART (pins 3, 4): proxy | 5 V | the Nano's UART pins | the Nano, over UART |

Push the slider toward the label of the mode you want. Each end of the
switch carries one throw of each pole (the board footprint puts pads 1 and
6 at one end, 3 and 4 at the other), and per the C&K JS series datasheet
the slider closes the common to the throws at the end it is pushed
toward (circuit diagram, position B: 2-1 and 5-4 closed, actuator on the
terminal-1 side). The datasheet numbers the pin opposite terminal 1 as 4;
the KiCad footprint calls that pad 6. Only the pad ends matter here.

The carrier pulls its data lines up to its own supply through 4.7 kOhm. A
carrier on the slot bus therefore always runs at 3.3 V, so it never pulls
a 3.3 V host's SDA and SCL up toward 5 V. A pull-up on the switch's control
line selects the UART side if the switch is between positions, which keeps
a carrier off the slot bus.

**Do not use `3V3 I2C` on a Loaf.** The slot bus runs at 5 V behind a level shifter
([SI1](https://github.com/feastorg/bread-infra/blob/main/spec/slice/slice-interface-1.md#logic-levels-and-pull-ups)),
and would pull a 3.3 V carrier's lines up to 5 V. Direct mode is only for a 3.3 V bus, which
no supported Loaf has. There it needs no Slice firmware: the host reads the EZO at
its own I2C address.

**On a Loaf use `5V UART`.** Today it works over USB only: the [bench test sketch](#firmware)
passes text between USB and one EZO at a time. The Nano firmware that would relay the EZO to the
slot bus does not exist yet, so the Loaf's controller cannot read an EZO.
**An EZO that was set to I2C must first go back to UART,** on the bench: send it `Baud,9600` over
I2C, or switch it by hand as its datasheet shows. The sketch does not hear it before that.

#### Changing a channel's mode

1. On the bench, set the EZO's protocol: `I2C,n` for direct mode, or
   `Baud,n` for proxy mode (Atlas EZO datasheets).
2. Power the Slice off.
3. Move the channel's switch. On a new board, check it once with a meter before a
   carrier goes on: pin 1 of J3 or J4 reads 3.3 V with its switch at the `3V3 I2C`
   end and 5 V at the `5V UART` end.

An EZO left in UART mode on the slot bus drives SDA from its TX line and
can hang the bus.

Two direct-mode carriers on one bus add two 4.7 kOhm pull-ups to the
host's own. Keep to at most two direct-mode carriers per bus.

**Give each EZO its own address first,** with `I2C,n`. Two of one type collide on
the bus, on this Slice or on another. As shipped, dissolved oxygen is 97, ORP 98,
pH 99, conductivity 100 and RTD 102.

### Firmware

Only a bench test sketch, a PlatformIO project in `firmware/`. It passes text between
USB and one EZO at a time in `5V UART` mode, switches each carrier off and on, and reads
the e-stop input, for the steps of [`docs/testing.md`](docs/testing.md). It has not run
on hardware. For the bus, Nano firmware that relays EZO traffic is still missing.

**D2 is the stack's e-stop.** Never make it an output and never switch its pull-up on: U5 keeps
such a sketch from holding the other Slices at run, but this Slice would no longer see a stop.
Do not run example sketches that use pins 2 to 5: D3 and D4 are INT and SYNC, and D5 is CH1_OFF, which must never
be driven high.
([Slice firmware](https://github.com/feastorg/bread-infra/blob/main/spec/slice/firmware.md#e-stop-input))

## Mechanical

### Carriers

Order the probe with an SMA plug. Atlas also sells the pH, conductivity and dissolved
oxygen probes with BNC, which does not fit the carrier's jack.

Each carrier is screwed flat on its own standoffs (A2, A3: four 3.2 mm
holes on 24 x 34 mm, no pins). Both lie turned 40 degrees from the board
edges, the SMA jack toward the front (far) edge and down, toward the
Nano's USB end. The holes also fit a carrier turned round by 180 degrees: go by
`SMA` and `HEADER` on the silk.

| Channel | Carrier centre (x, y from the bus and top edges) | Header |
| --- | --- | --- |
| CH1 | 53.0, 37.0 mm | J3 |
| CH2 | 49.0, 80.0 mm | J4 |

Use 3/16 in (4.78 mm) #4-40 female-female hex standoffs, 3/16 in across
flats (RAF 2052-440-AL or equal), not the 11 mm ones in the Atlas kit,
with a #4-40 x 1/8 in pan screw at each end (two 5/32 in ones can meet inside the
standoff).

Heights above the Slice's top copper: the carrier PCB is 1.59 mm (Atlas's
STEP model of the carrier). Its EZO sockets top out 7.0 mm above the
carrier's top face by the carrier datasheet (Gen 2, V 1.6, page 2) and
8.7 mm in Atlas's STEP model, which is of an older board. The EZO adds
5.0 mm above the socket (EZO-pH datasheet, V 6.2, page 6: 10.8 mm
overall, of which 5.8 mm is pin), or 5.29 mm in Atlas's EZO model. The
slice case roof is 21.57 mm above the top copper.

| Standoff | EZO top | Clearance to the roof |
| --- | --- | --- |
| 3/16 in, datasheets | 4.78 + 1.59 + 7.0 + 5.0 = 18.4 mm | 3.2 mm |
| 3/16 in, 3D models | 4.78 + 1.59 + 8.7 + 5.29 = 20.4 mm | 1.2 mm |
| Atlas kit, 11 mm | 24.6 to 26.6 mm | hits the roof |

`slice.yaml` declares the 20.4 mm. Under the carrier, its lowest part in
Atlas's STEP is the SMA body, 2.0 mm below it, 2.8 mm above the Slice on
3/16 in. The Slice has no
part under either carrier or probe plug; only three tented GND vias sit
under the carriers.

The dimension drawing in Atlas's carrier datasheet (Atlas Scientific,
Electrically Isolated EZO Carrier Board Gen 2, V 1.6, page 2) shows an
exposed metal ring at each hole, and its schematic does not show the
holes. Either way the Slice keeps copper out of a 4 mm radius round
each standoff hole, so a metal standoff, the #4-40 screw head (4.6 mm)
or nut (4.75 mm) touches no net and cannot tie the carrier to the Slice
ground. Atlas publishes the same datasheet at
[files.atlas-scientific.com](https://files.atlas-scientific.com/electrically-isolated-ezo-carrier-board.pdf).

### Cable to the carrier

The carrier's own right-angle header is used as it comes. A 3-inch
(76 mm) 5-wire female-to-female 26 AWG jumper runs straight back from it
to J3 or J4, a vertical 1x05 male header on the carrier's axis, about
19 mm behind the carrier's header edge. The pins are in the carrier's
order: 1 VCC, 2 OFF, 3 GND, 4 TX/SDA, 5 RX/SCL, so no wire crosses. The
cable is longer than the run: fold the slack flat on the board beside
the housing, not up toward the case roof.

### Probe plug and panel notches

The SMA jack and the mated probe plug (about 21 mm, nut and boot) stay
inside the case, behind the removable front panel. The probe's coax
leaves the boot straight on, at the carrier's 40 degrees, and crosses the
front panel through one notch per channel. In the slot frame (A along the
panel, 0 at the bus row centre, + toward the top edge; N up, top copper at
N -1.27):

| Channel | Marker | Notch A | Notch top N | Coax crosses the panel |
| --- | --- | --- | --- | --- |
| CH1 | CE1 | +13.43 to +19.83 | 7.43 | A +16.6 |
| CH2 | CE2 | -32.93 to -26.53 | 7.43 | A -29.7 |

Each notch is open at the bottom, into the wire slot below the panel.
CE1 and CE2 (`KMLib_Mechanical:Cable_Exit_W5.4mm`, no pads, not in the
BOM or the position files) mark where each coax crosses the panel face.
`slice.yaml` excepts them from `zones.front_edge` and declares the coax
top, 8.2 mm above the top copper, in `hardware.heights`. The case
library cuts each notch over its marker's courtyard, 0.5 mm wider on
each side, from the slot up to 0.5 mm above the coax: N -1.27 + 8.2 +
0.5 = N 7.43.

Crossing the 2.0 mm panel face at 40 degrees, the 2.8 mm coax spans A
+13.98 to +19.32 (CH1) and -32.37 to -27.04 (CH2), 5.33 mm; the markers
are 5.4 mm wide. The SMA axis sits 2.0 mm above the carrier's bottom
face (Atlas's STEP model), so on the 4.78 mm standoffs it is 6.78 mm
above the top copper (N 5.51), and the coax tops out at 8.18 mm (N 6.91),
above the slot's N 6.0 top: as laid it does not pass under the panel.
Bent down in an R15 S-curve to N 4.3, the coax would pass under the slot
top in about 8.4 mm of run, inside the 9.9 mm (CH1) and 15.1 mm (CH2) of
free coax before the panel; the notch keeps the coax straight instead of
pressed against the slot edge.

Outside the case CH1's coax crosses in front of CH2's exit; that is
accepted.

The fit above is checked against the case library's L case, not a
printed one.

### Front zone

What may sit near the front edge, how far a plug may reach and how a
notch is sized are not yet written down for board designers
(bread-infra#43). This board follows the case design's numbers: nothing
on the board crosses the far edge, the plugs end behind the panel, and
the notches stay clear of the corner towers.

## Power

- U1 (AP63205) makes +5V from the bus +12V: the Nano, the LED, proxy-mode
  carriers and U2.
- U2 (AP7361C-33E LDO) makes +3V3 from +5V: direct-mode carriers and the
  Qwiic jack.

Per the Atlas carrier datasheet (Atlas Scientific, Electrically Isolated
EZO Carrier Board Gen 2, V 1.6, page 3), a carrier with an EZO draws 53 to 82 mA
at 5 V and 84 to 97 mA at 3.3 V, depending on the circuit. The highest figures, 82 and
97 mA, are for conductivity with no probe: in water it takes more, and the datasheet
does not say how much. Measure it on the first board.

## Provenance

The circuit is re-entered from **SLC_PHDO R0 2022**, the BREAD pH and
dissolved-oxygen carrier published on OSF:
[osf.io/zbg98](https://osf.io/zbg98/). That board had two carrier sockets
with I2C/UART jumpers and ran both carriers from 5 V. This revision keeps
its socket order and Nano pins and adds the switched supply, the 3.3 V
rail, local decoupling and the r2 Nano template's bus block (12 V buck,
slot bus, bus links, option-B Nano supply), here on the L format.

---

<div align="center">
  <p>
    <img src="https://img.shields.io/badge/Developed_by-UWO--FAST--et--al-orange" alt="Developed by UWO-FAST et al.">
    <img src="https://img.shields.io/badge/Powered_by-Open_Source-blue" alt="Powered by Open Source">
  </p>
</div>
