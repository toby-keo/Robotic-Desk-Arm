# Robotic Desk Arm

A 5-servo robotic arm that sits on a desk and sorts three balls of different sizes into a tray on its own. Press a button and it picks each ball up off its stand, swings over and drops it in, no camera involved.

<!-- Add a photo or GIF here once it's built -->

## What's in it

- **Mechanical:** 3D-printed parts modeled in Onshape: a rotating base, two arm links, a wrist and a gear-coupled claw. One servo drives both fingers, so the claw adapts to 25, 40 and 60 mm balls.
- **Electronics:** Arduino Uno driving 3 MG996R and 2 MG90S servos, on a separate 6 V supply.
- **Firmware:** Arduino C++. It solves inverse kinematics on the Uno to turn a target point into joint angles, moves in smooth straight lines, checks every move against a safe zone, and keeps servo calibration in EEPROM.

About 38 cm tall fully extended, with a reach of roughly 17 cm. Total parts cost is around $150.

## Status

The design and firmware are done. The firmware compiles for the Uno and the motion has been checked in simulation. Parts are being modeled and printed now. Hardware assembly and testing come next.

## Repo

- `firmware/`: Arduino sketch
- `cad/stl/`: printable parts
- `cad/dxf/`: 2D profiles used in Onshape
- `docs/`: build notes (wiring, printing, calibration) and the design parameters
