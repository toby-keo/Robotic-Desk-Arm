# Build notes

## Parts

3× MG996R servos, 2× MG90S servos, Arduino Uno, 6 V 5 A power supply with a switch and a 1000 µF capacitor, M2/M3/M4 screws, a 12 mm board (457 × 305 mm) for weight, three balls (25, 40, 60 mm), a shallow tray and rubber strip for the claw pads.

## Printing

The parts are designed for PLA or PETG at 0.2 mm layers, 3–4 walls and 20–30% infill. Every STL is already oriented to print without supports. `ARM-00-fit-test-coupon.stl` is a small test piece for checking servo pocket tolerances before committing to the full parts.

`ARM-finger-b.stl` is a repaired mesh. The original had duplicate triangles and wouldn't import cleanly into Onshape.

## Wiring

| Pin | Connects to |
|---|---|
| D3 / D5 / D6 / D9 / D10 | Yaw / shoulder / elbow / wrist / claw servo signal |
| D2 | Start button to GND |
| GND | Servo supply ground |

The servos run off the 6 V supply, not the Uno. The two share only a ground.

## Firmware

The sketch is built for the Arduino Uno with the Servo and EEPROM libraries. I also compile it with avr-gcc through `firmware/build.sh`, which builds cleanly with all warnings on and uses about 46% of flash and 26% of RAM.

A serial console at 115200 baud handles calibration. Each joint's centre angle and direction can be set and jogged live, and the values are saved to EEPROM so they survive a power cycle. Once calibrated, the full pick-and-place routine runs from the start button or a `run` command.

## Design parameters

`spec.js` holds every dimension the parts and firmware are based on, so the CAD and the code use the same numbers.
