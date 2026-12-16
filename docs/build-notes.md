# Build notes

## Parts

3× MG996R servos, 2× MG90S servos, Arduino Uno, 6 V 5 A power supply with a switch and a 1000 µF capacitor, M2/M3/M4 screws, a 12 mm board (457 × 305 mm) for weight, three balls (25, 40, 60 mm), a shallow tray and rubber strip for the claw pads.

## Printing

PLA or PETG, 0.2 mm layers, 3–4 walls, 20–30% infill, no supports. The files are already oriented. Print `ARM-00-fit-test-coupon.stl` first to check your servos fit.

`ARM-finger-b.stl` is a repaired mesh. The original had duplicate triangles and wouldn't import cleanly into Onshape.

## Wiring

| Pin | Connects to |
|---|---|
| D3 / D5 / D6 / D9 / D10 | Yaw / shoulder / elbow / wrist / claw servo signal |
| D2 | Start button to GND |
| GND | Servo supply ground |

The servos get power from the 6 V supply, never from the Uno. Only the grounds are connected.

## Firmware

Open `firmware/desk_arm/desk_arm.ino` in the Arduino IDE, select Arduino Uno and upload. `firmware/build.sh` does the same build from the command line with avr-gcc.

To calibrate, open the Serial Monitor at 115200 baud and type `?` to list the commands. Set each joint's centre and direction, then `save`. After that, `run` (or the button) does the full routine.

## Design parameters

`spec.js` holds every dimension that the parts and firmware were generated from.
