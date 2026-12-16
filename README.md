# Robotic Desk Arm

A 5-servo robotic arm that sits on a desk and sorts three balls of different sizes into a tray on its own, with no camera involved.

Three balls (25, 40 and 60 mm) sit on small stands in an arc in front of the arm, with a tray off to one side. When you press the start button, the arm turns to the largest ball, lowers its open claw straight down around it, closes, and lifts. Then it swings over to the tray and lets go. It repeats this for the medium ball and then the small one, and goes back to its home position when it's done. The whole routine takes about half a minute.

The arm doesn't see anything. It knows where each stand is, and for every move it works out the angle each joint needs to put the claw exactly there.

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
