# 2-Channel Atlas EZO Carrier (ACAR)

A BREAD Slice that carries two Atlas Scientific EZO circuits, each on an
Atlas Electrically Isolated EZO Carrier Board Gen 2. Any EZO circuit the
carrier supports fits a channel: pH, ORP, dissolved oxygen, conductivity,
RTD temperature and others. The carrier provides the galvanic isolation
and the probe's SMA connector.

The two-channel board is the L format (100 x 145 mm, 2 layers, Arduino
Nano, the r2 Nano template's bus block). A one-channel S version is
Slice_ACAR_S2L. Both grew out of the 2022 pH and dissolved-oxygen board,
Slice_PHDO.

> **Status:** first revision (G3 r1). Not built or tested.

## Mechanical

### Carriers

Each carrier is screwed flat on its own standoffs (A2, A3: four 3.2 mm
holes on 24 x 34 mm, no pins). Both lie turned 40 degrees from the board
edges, the SMA jack toward the front (far) edge and down, toward the
Nano's USB end:

| Channel | Carrier centre (x, y from the bus and top edges) | Header |
| --- | --- | --- |
| CH1 | 53.0, 37.0 mm | J3 |
| CH2 | 49.0, 80.0 mm | J4 |

Use 6 mm standoffs (#4-40 or M3), not the 11 mm ones in the Atlas kit.
On 6 mm the carrier with its EZO stands about 18.8 mm above the Slice,
inside the 21.6 mm the slice case leaves above the board. On 11 mm it
would stand about 23.8 mm and hit the case roof.

The carrier's four mounting holes are plated: the dimension drawing in
Atlas's carrier datasheet (feastorg/ezo-vendor-sheets,
accessories/electrically-isolated-ezo-carrier-board.pdf, p.2) shows a
bare copper ring at each, and its schematic does not show them joined to
any net. Either way the Slice keeps copper out of a 4 mm radius round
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

| Channel | Notch A | Notch top N | Coax crosses the panel |
| --- | --- | --- | --- |
| CH1 | +13.9 to +19.4 | 9.0 | A +16.6 |
| CH2 | -32.4 to -27.0 | 9.0 | A -29.7 |

Each notch is open at the bottom, into the wire slot below the panel.
Outside the case CH1's coax crosses in front of CH2's exit; that is
accepted.

No L-format tray or front panel exists yet (bread-mechanical #17): the
fit above is checked against the L row of the case design, not a printed
case. The case tooling takes panel notches only from parts that reach
past the board's far edge, so these two notches have to be entered by
hand until it can take a cable exit.

### Front zone

What may sit near the front edge, how far a plug may reach and how a
notch is sized are not yet written down for board designers
(bread-infra#43). This board follows the case design's numbers: nothing
on the board crosses the far edge, the plugs end behind the panel, and
the notches stay clear of the corner towers.

## Modes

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

Direct mode needs no Slice firmware: the host reads the EZO at its own I2C
address. Proxy mode needs Nano firmware that relays EZO traffic; it does
not exist yet.

### Changing a channel's mode

1. On the bench, set the EZO's protocol: `I2C,n` for direct mode, or
   `Baud,n` for proxy mode (Atlas EZO datasheets).
2. Power the Slice off.
3. Move the channel's switch.

An EZO left in UART mode on the slot bus drives SDA from its TX line and
can hang the bus.

Two direct-mode carriers on one bus add two 4.7 kOhm pull-ups to the
host's own. Keep to at most two direct-mode carriers per bus.

## Channel pin map (Arduino Nano)

| Nano pin | Net | Use |
| --- | --- | --- |
| D2 | E_STOP | slot bus |
| D3 | INT | slot bus |
| D4 | SYNC | slot bus |
| A4 / A5 | I2C_DAT / I2C_CLK | slot bus I2C |
| D5 | CH1_OFF | channel 1 carrier OFF |
| D6 | CH2_OFF | channel 2 carrier OFF |
| D7 | CH1_TX | Nano TX to channel 1 carrier RX (proxy) |
| D8 | CH1_RX | channel 1 carrier TX to Nano RX (proxy) |
| D9 | CH2_TX | Nano TX to channel 2 carrier RX (proxy) |
| D10 | CH2_RX | channel 2 carrier TX to Nano RX (proxy) |
| D12 | LED | WS2812 status LED |

D5 to D10 keep the 2022 board's pin choices. The status LED, on D5 in the
Slice template, moves to D12.

OFF has no pull-up on this board; the carrier pulls it up itself. Drive it
open-drain: output LOW turns the carrier and its EZO off, input (high
impedance) turns them on. Do not drive it high: a 5 V high would reach a
3.3 V carrier in direct mode.

## Power

- U1 (AP63205) makes +5V from the bus +12V: the Nano, the LED, proxy-mode
  carriers and U2.
- U2 (AP7361C-33E LDO) makes +3V3 from +5V: direct-mode carriers and the
  Qwiic jack.

Per the Atlas carrier datasheet (feastorg/ezo-vendor-sheets,
accessories/electrically-isolated-ezo-carrier-board.pdf, p.3), a carrier with an EZO draws 53 to 82 mA
at 5 V and 84 to 97 mA at 3.3 V, depending on the circuit.

## Provenance

The circuit is re-entered from **SLC_PHDO R0 2022**, the BREAD pH and
dissolved-oxygen carrier published on OSF:
[osf.io/zbg98](https://osf.io/zbg98/). That board had two carrier sockets
with I2C/UART jumpers and ran both carriers from 5 V. This revision keeps
its socket order and Nano pins and adds the switched supply, the 3.3 V
rail, local decoupling and the r2 Nano template's bus block (12 V buck,
slot bus, bus links, option-B Nano supply), here on the L format.

## Documentation

Please refer to the [docs](/docs) for more info.

---

<div align="center">
  <p>
    <img src="https://img.shields.io/badge/Developed_by-UWO--FAST--et--al-orange" alt="Developed by UWO-FAST et al.">
    <img src="https://img.shields.io/badge/Powered_by-Open_Source-blue" alt="Powered by Open Source">
  </p>
</div>
