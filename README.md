# Robotic Desk Arm

A small 3D-printed, 5-servo desk arm driven by an Arduino Uno. Press a button and it picks up three balls of different sizes (25, 40 and 60 mm) from little stands, one at a time, and drops each one into a tray. No camera: the arm knows where each stand is and works out every joint angle itself with inverse kinematics.

The parts were designed around Onshape, the firmware is written in the Arduino IDE, and the whole thing is meant to come in at about **$150** in parts.

> **Status: version 1, not built yet.** The design has been checked as far as a computer allows: every printed part is a watertight solid, the full three-ball routine runs in simulation without any part hitting another, joint torques and tipping margin are calculated, and the firmware compiles cleanly for the Uno. Nothing has been printed, wired or powered yet. Servo sizes vary between brands, so expect to adjust a few dimensions after the first fit test.

## At a glance

| | |
|---|---|
| Joints | 5: yaw (base turn, ±90°), shoulder, elbow, wrist, claw |
| Servos | 3 × MG996R (yaw, shoulder, elbow), 2 × MG90S (wrist, claw) |
| Controller | Arduino / Elegoo Uno R3 (ATmega328P), powered over USB |
| Servo power | Separate 6 V 5 A supply, common ground with the Uno |
| Link lengths | Shoulder height H0 = 71.85 mm, upper arm L1 = 95 mm, forearm L2 = 95 mm, wrist to ball centre L3 = 92 mm |
| Height | 376 mm (14.8 in) stretched straight up, 7.9 in in its folded "L pose" |
| Reach | Claw centre 110–172 mm from the base axle at ball height. Stands and tray sit 150 mm out |
| Task | Balls on stands at yaw −60° / −20° / +20°, tray at +75°. About 33 s for the whole routine |
| Printed parts | 11 parts + 1 fit-test coupon, about 274 g of plastic, every part fits in 130 × 130 mm, no supports |
| Firmware size | 14.9 KB of 32 KB flash (46%), 542 B of 2 KB RAM (26%) |

## Repository layout

```
firmware/
  desk_arm/desk_arm.ino   Arduino sketch (open this in the Arduino IDE)
  build.sh                optional command-line build with avr-gcc
cad/
  stl/                    print-ready STL files, already oriented flat side down
  dxf/                    2D profiles of the plates and fingers for importing into Onshape
docs/
  spec.js                 the design numbers every part and the firmware were generated from
```

## How it works

- **Kinematics.** The shoulder, elbow and wrist turn about parallel axes, so they all move in one vertical plane, and the yaw servo turns that plane. The wrist keeps the claw pointing straight down, which means the wrist is always 92 mm above the target. That reduces the problem to a two-link arm that the Uno solves with the law of cosines (elbow-up solution).
- **Motion.** Straight-line moves with smoothstep easing: 30 mm/s near the balls and 100 mm/s in free air. Before every move the firmware checks that the target and the whole path stay inside the collision-tested zone (r 125–190 mm, z 28–92 mm) and clamps each servo to its limits.
- **Claw.** Two fingers with meshing gear sectors (module 1.5, 20 teeth), so one servo opens both fingers symmetrically and every ball ends up centred. Rubber pads on the fingers are needed for the 60 mm ball to grip reliably.
- **Order.** Large ball first, then medium, then small, so the arm never carries a ball over another stand.
- **Calibration.** Each servo's centre pulse, microseconds per degree and direction are set from the Serial Monitor and saved in EEPROM.

## Bill of materials

Prices are typical US prices, not live quotes. Shipping and tax are extra.

**From the Elegoo starter kit:** Uno R3 + USB cable, breadboard and jumper wires, push button, LED + 220 Ω resistor (optional), SG90 servo (for practice).

| Item | Qty | ~Price |
|---|---|---|
| MG996R metal-gear servos (pack of 3–4) | 3 used | $24 |
| MG90S metal-gear micro servos (pack of 4–5) | 2 used | $12 |
| 6 V 5 A DC supply, 5.5 × 2.1 mm barrel plug | 1 | $15 |
| Barrel-jack to screw-terminal adapter (female) | 1 | $7 |
| 1000 µF electrolytic capacitor, 16 V or more | 1 | $7 |
| Rocker or toggle switch, 5 A or more (servo kill switch) | 1 | $8 |
| 20 AWG hook-up wire, red and black | 1 | $10 |
| 5-way lever-nut connectors (Wago 221-415 style) | 2 | $10 |
| M2 / M3 / M4 screw, nut and washer assortment | 1 | $17 |
| M3 nylon-lock nut (claw pivot) | 1 | $2 |
| #6 × 1-5/8 in round-head wood screws (base to board) | 4 | $3 |
| Small cable ties | 10+ | $5 |
| Plywood or MDF board, 457 × 305 × 12 mm (18 × 12 in) | 1 | $8 |
| Balls: ~25 mm, 40 mm ping-pong, ~60 mm foam (~25 g) | 3 | $9 |
| Shallow tray, 130 × 130 mm, 50 mm tall at most (bought, not printed) | 1 | $2 |
| Self-adhesive rubber strip for the claw pads | 1 | $3 |
| 3D printing of all 12 files (online quote, PETG) | 1 | $67 |
| Digital calipers | 1 | $12 |

Fastener breakdown: 12 × M4×16 with nuts and washers (big servos), 4 × M3×12 + nuts, 3 × M3×8, 1 × M3×20 (bracket, anti-tilt pegs, claw pivot), 6 × M2×10 with nuts (micro servos).

## Printing

| Setting | Value |
|---|---|
| Material | PLA works, PETG is tougher and handles heat better |
| Layer height | 0.2 mm |
| Walls | 3–4 |
| Infill | 20–30% |
| Supports | None |
| Orientation | As in the files (already flat side down) |
| Scale | 100%, millimetres |

Print one of each file in `cad/stl/`. **Print `ARM-00-fit-test-coupon.stl` first** and check that your real servos drop into its windows with light finger pressure. It also has a row of trial screw holes (2.6–4.6 mm) so you can pick the hole size your screws self-tap into.

| File | Part |
|---|---|
| `ARM-00-fit-test-coupon.stl` | Servo window and screw-hole test plate |
| `ARM-base.stl` | Base box, holds the yaw servo, screws to the board |
| `ARM-turret.stl` | 116 mm turntable disc with three anti-tilt pegs |
| `ARM-bracket.stl` | Shoulder servo bracket |
| `ARM-upper-arm.stl` | Upper arm plate (5 mm) |
| `ARM-forearm.stl` | Forearm plate (4 mm) |
| `ARM-palm.stl` | Palm, holds the claw servo |
| `ARM-finger-a.stl`, `ARM-finger-b.stl` | Gear-coupled claw fingers |
| `ARM-stand-S.stl`, `-M`, `-L` | Ball stands (ball centre 34 mm above the board) |

`ARM-finger-b.stl` was repaired on Dec 16 2026: the original mesh had overlapping layers and duplicate triangles and failed to import cleanly into Onshape. The shape and size are unchanged. `ARM-finger-a.stl` has a milder version of the same flaw; if it gives import errors, it can be repaired the same way.

The DXF files in `cad/dxf/` are the flat outlines of the upper arm, forearm, palm and both fingers, with the joint axle at the origin. In Onshape, use *Insert DXF or DWG* in a Top-plane sketch (millimetres) and extrude to thickness.

## Wiring

| Uno pin | Connects to |
|---|---|
| D3 | Yaw servo signal |
| D5 | Shoulder servo signal |
| D6 | Elbow servo signal |
| D9 | Wrist servo signal |
| D10 | Claw servo signal |
| D2 | Start button (other leg to GND, uses the internal pull-up) |
| D13 | On-board LED (lights while the routine runs) |
| GND | Servo supply ground (the common ground wire) |

- All servo red and brown/black wires go to two lever connectors fed from the 6 V supply through the switch. The 1000 µF capacitor goes across the two connectors (long leg to +, stripe to −).
- **Never connect the 6 V line to the Uno's 5 V pin or any other Uno pin.** Only the grounds are joined.
- Plug in the USB cable and the common ground before switching on servo power.

## Firmware

### Arduino IDE (recommended)

1. Open `firmware/desk_arm/desk_arm.ino`.
2. Tools → Board → **Arduino Uno**, then pick the port. Some Elegoo boards need the CH340 USB driver.
3. Upload. The `Servo` and `EEPROM` libraries ship with the IDE.
4. Open the Serial Monitor at **115200 baud** with line ending **Newline**.

If your Onshape model ends up with different link lengths, update `H0`, `L1`, `L2` and `L3` in the "YOUR ARM" block at the top of the sketch.

### Command line (optional)

`firmware/build.sh` builds a `.hex` with avr-gcc, without the IDE. It needs `avr-gcc`, `avr-libc` and source checkouts of [ArduinoCore-avr](https://github.com/arduino/ArduinoCore-avr) and the [Servo](https://github.com/arduino-libraries/Servo) library:

```sh
git clone --depth 1 https://github.com/arduino/ArduinoCore-avr vendor/ArduinoCore-avr
git clone --depth 1 https://github.com/arduino-libraries/Servo vendor/Servo
./firmware/build.sh          # writes build/desk_arm.hex
avrdude -p atmega328p -c arduino -P /dev/ttyACM0 -b 115200 -U flash:w:build/desk_arm.hex:i
```

Set `CORE=` and `SERVO=` if the checkouts live somewhere else.

### Serial commands

| Command | What it does |
|---|---|
| `?` | List commands |
| `a` / `x` | Servos on (hold the arm in the L pose first) / servos off |
| `p` | Print joint angles, pulses and the claw position |
| `j J deg` | Move joint J (0 yaw, 1 shoulder, 2 elbow, 3 wrist, 4 claw) to deg from the L pose |
| `u J us` | Send joint J a raw pulse (for lining up horns) |
| `c J us` / `s J value` / `d J 1\|-1` | Set centre pulse, µs per degree, direction of joint J |
| `save` / `load` | Store or recall the calibration in EEPROM |
| `g r z yaw` | Move the claw to a point (mm, mm, degrees), pointing down |
| `grip deg` | Set the claw angle |
| `home` | Go to the home pose |
| `run` | Do the whole pick-and-place (same as the button) |

Any key stops a move in progress.

## Build order

1. Order servos and book printing first: those set the schedule.
2. Print and test the fit coupon with your real servos, adjust clearances if needed.
3. Print the rest, assemble from the base up in the L pose (upper arm vertical, forearm horizontal, claw down, every servo at 1500 µs).
4. Wire with the power off, check continuity, then power up.
5. Calibrate each joint over serial, `save`, test single moves with `g`, then `run`.

## Known limitations

- Servo dimensions in the model are typical MG996R / MG90S values. Clones differ, so measure yours.
- Hobby servos give no position feedback, so a bump or flex goes unnoticed by the firmware.
- The 60 mm ball needs rubber claw pads; bare plastic is marginal on friction.
- PLA softens around 55 °C. Keep the arm away from heat, or print in PETG.
- The firmware's safe zone allows r up to 190 mm, but the arm can't actually reach beyond about 155–170 mm at ball height. The task points are all well inside that.

## Design reference

`docs/spec.js` holds every dimension the STL files, the DXF profiles and the firmware constants were generated from (servo sizes, link lengths, gear geometry, joint limits, ball and station positions). If you change the design, change it there first.
