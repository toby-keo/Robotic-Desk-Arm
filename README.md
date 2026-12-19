# Robotic Desk Arm

A 5-servo robotic arm that sorts three balls of different sizes into a tray on its own. It has no camera. It works entirely from inverse kinematics, which is the math that turns a target point into joint angles.

I modeled every part and the full assembly in Onshape: a rotating base and turret, two arm links, a wrist, and a claw whose two fingers are linked by meshing gear teeth, so a single servo drives both of them. All of the dimensions come from one parameter file, so the CAD and the firmware always use the same numbers. The Arduino firmware was written with Claude (see Acknowledgments). It plans each move, calculates the joint angles and moves the claw in smooth straight lines inside a collision-checked safe zone. The electronics run the servos off their own 6 V supply, since together they can draw several amps, far more than the Uno can provide.

Press the start button, and the arm picks up the large, medium and small balls one at a time and drops each one in the tray. Then it returns home. The whole routine takes about half a minute.

![Desk arm CAD model moving each joint](media/desk-arm-all-joints.gif)

*The full assembly in Onshape, moving the base, shoulder, elbow and claw.*

You can open the full CAD model in Onshape here: [Desk arm in Onshape](https://cad.onshape.com/documents/b7b3cbb86b70cef9560da04e/w/7d5579d7b5a6791226fe4556/e/252a9ca4cf5061b7ef86441e). It has every part and the assembly, and you can rotate it and move the joints in your browser.

## How it works

**Mechanical.** The 3D-printed parts are modeled in Onshape: a rotating base, two arm links, a wrist and a gear-coupled claw. The shoulder, elbow and wrist all pivot in the same vertical plane, and the base turns that plane to face each ball. The two claw fingers have meshing gear teeth, so a single servo opens and closes both of them together. That lets the same claw grip a 25, 40 or 60 mm ball.

**Electronics.** An Arduino Uno is the controller. It's powered over USB and sends a control pulse to each servo on pins D3, D5, D6, D9 and D10. The three MG996R servos (base, shoulder, elbow) do the heavy lifting, and two MG90S micro servos handle the wrist and claw. The servos can draw several amps together, which is far more than the Uno can supply, so they run off a separate 6 V 5 A supply with a kill switch. A 1000 µF capacitor across that supply absorbs current spikes, and the supply's ground is tied to the Uno's ground so the control signals have a common reference. The start button is on D2 and uses the Uno's internal pull-up resistor.

**Firmware.** The firmware is written in C++ in the Arduino IDE and uses the Servo and EEPROM libraries. For each move, the Uno runs inverse kinematics, using the law of cosines, to convert the target position into joint angles. It moves the claw in straight lines that ease in and out, and it refuses any move that would leave the tested safe zone. A serial console handles calibrating and jogging each servo, and the calibration is saved to EEPROM. The compiled sketch uses about 46% of the Uno's flash.

About 38 cm tall fully extended, with a reach of roughly 17 cm. Total parts cost is around $150.

## Status

The design and firmware are done. The firmware compiles for the Uno and the motion has been checked in simulation. Every part is modeled and the full assembly moves in Onshape. Printing, hardware assembly and testing come next.

## Repo

- `firmware/`: Arduino sketch
- `cad/stl/`: printable parts
- `cad/dxf/`: 2D profiles used in Onshape
- `media/`: animations of the CAD model
- `docs/`: build notes (parts, wiring, printing, calibration) and the design parameters

## Acknowledgments

I used Claude, an AI assistant from Anthropic, to help put this repo together: writing the Arduino firmware, organizing the files and assisting in the README and build notes.
