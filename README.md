# Robotic Desk Arm

A 5-servo robotic arm that sits on a desk and sorts three balls of different sizes into a tray on its own, with no camera involved.

Three balls (25, 40 and 60 mm) sit on small stands in an arc in front of the arm, with a tray off to one side. When you press the start button, the arm turns to the largest ball, lowers its open claw straight down around it, closes, and lifts. Then it swings over to the tray and lets go. It repeats this for the medium ball and then the small one, and goes back to its home position when it's done. The whole routine takes about half a minute.

The arm doesn't see anything. It knows where each stand is, and for every move it works out the angle each joint needs to put the claw exactly there.

![Desk arm CAD model moving each joint](media/desk-arm-all-joints.gif)

*The full assembly in Onshape, moving the base, shoulder, elbow and claw.*

You can open the full CAD model in Onshape here: [Desk arm in Onshape](https://cad.onshape.com/documents/b7b3cbb86b70cef9560da04e/w/7d5579d7b5a6791226fe4556/e/252a9ca4cf5061b7ef86441e). It has every part and the assembly, and you can rotate it and move the joints in your browser.

## How it works

### Mechanical

Every part was modeled in Onshape around one shared set of dimensions (`docs/spec.js`), so the CAD and the firmware use the same numbers.

**Base and turret.** The base is a 100 × 100 × 34 mm housing that screws to a 457 × 305 mm, 12 mm thick board, which adds weight so the arm can't tip over. The yaw servo sits inside with its shaft pointing up, and the 116 mm turret disc mounts directly to its horn. Three pegs under the turret stop 0.5 mm above the base. If the arm gets pushed sideways, the turret lands on the base instead of bending the servo shaft.

**Shoulder bracket.** The bracket bolts to the turret and holds the shoulder servo, with its axle 71.85 mm above the board.

**Upper arm and forearm.** Both links are 95 mm between axles and are flat plates (5 mm and 4 mm) cut from 2D profiles. Each plate carries the next servo, so the joints stack sideways. I worked out that side-to-side stack, and which way each servo faces, so nothing collides and the claw ends up centered on the base's rotation axis. That keeps the math simple: the base angle only aims the arm and never has to correct for an offset.

**Wrist and palm.** A micro servo tilts the palm to keep the claw pointing straight down. The palm sits on a 10 mm printed spacer so the claw clears the forearm as the wrist moves.

**Claw.** The two fingers are linked by real involute gear teeth (module 1.5, 20 teeth, 20° pressure angle, 0.3 mm backlash), so one servo drives both and they always close symmetrically. I checked the contact geometry for all three ball sizes. Even the 60 mm ball only needs a friction coefficient of about 0.32 to stay put, which the rubber pads cover easily, and each finger can press with up to about 3.5 N.

**Stands and test coupon.** Three printed stands hold the balls at a known height. A small fit-test coupon checks servo pocket tolerances (0.35 mm clearance per side) before printing the full parts.

### Electronics

An Arduino Uno is the controller. It's powered over USB and sends a control pulse to each servo on pins D3, D5, D6, D9 and D10. Three MG996R servos (base, shoulder, elbow) do the heavy lifting, and two MG90S micro servos handle the wrist and claw.

I sized the power from the servo specs. All five draw about 3.2 A while moving, but up to 8.9 A if they all stall at once, which is far beyond what the Uno can supply. They run off a separate 6 V 5 A supply with a kill switch. A 1000 µF capacitor across the supply absorbs current spikes, and the supply's ground is tied to the Uno's ground so the signals have a common reference. The start button is on D2 and uses the Uno's internal pull-up resistor.

### Firmware

The firmware is about 270 lines written in the Arduino IDE, using the Servo and EEPROM libraries.

- **Inverse kinematics.** For every move, the Uno converts a target point into joint angles using the law of cosines, and keeps the claw pointing straight down.
- **Smooth, straight motion.** The claw travels in straight lines with eased starts and stops, at 100 mm/s while traveling and 30 mm/s near the balls. The base turns at up to 45°/s.
- **Safety limits.** Every joint has hard angle limits, and any move outside the zone I collision-checked in CAD is refused.
- **Task planning.** It picks the large ball first because it's closest to the tray, so the arm never carries a ball over one that's still on a stand. Each ball has its own grip angle so the claw squeezes it firmly without stalling.
- **Calibration console.** A serial console sets each servo's center, direction and scale, jogs single joints or moves the claw to a point, and saves the calibration to EEPROM so it survives power cycles.

The sketch compiles cleanly with all warnings on and uses about 46% of the Uno's flash and 26% of its RAM.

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

I used Claude, an AI assistant from Anthropic, to help put this repo together: organizing the files and assisting in the README and build notes.
