# Robotic Desk Arm

A 5-servo robotic arm that sorts three balls of different sizes into a tray autonomously. 

I modeled every part and the full assembly in Onshape: a rotating base, two arm links, a wrist, and a claw whose two fingers are linked by meshing gear teeth. It stands about 38 cm tall when fully extended, with a reach of roughly 17 cm from the center of the base. Total parts cost is around $200. I used an Arduino Uno alongside firmware in the Arduino IDE application that stores information in the Uno's flash. It will plan each move, calculate the joint angles, and move the claw in smooth straight lines inside a collision-checked safe zone. The electronics run the servos off their own 6 V supply, since together they can draw more than the Uno can provide.

Press the start button, and the arm picks up the large, medium, and small balls one at a time and drops each one in the tray. Then it returns home. The whole routine takes about half a minute.

![Desk arm CAD model moving each joint](media/desk-arm-all-joints.gif)

*The full assembly in Onshape, moving the base, shoulder, elbow, and claw. (Note: this is version 1 with straight fingers, not curved)*

You can open the full CAD model 1 in Onshape here: [Desk arm 1 in Onshape](https://cad.onshape.com/documents/b7b3cbb86b70cef9560da04e/w/7d5579d7b5a6791226fe4556/e/252a9ca4cf5061b7ef86441e). It has every part and the assembly, and you can rotate it and move the joints in your browser.
You can open the current trial fingers in Onshape here: [Desk Arm 2 in Onshape](https://cad.onshape.com/documents/a4110d08c08bd37ae9785059/w/2f34f83dcd66c65c43b471c6/e/d4aa333c2adccf4ec86e2d9c?renderMode=0&uiState=6b2f093dce1aa996fc6e015b) 

## Components

**Mechanical** - The 3D-printed parts are modeled in Onshape: a rotating base, two arm links, a wrist, and a gear-coupled claw. The shoulder, elbow, and wrist all pivot in the same vertical plane, and the base turns that plane to face each ball. The two claw fingers have meshing gear teeth, so a single servo opens and closes both of them together. I chose MG996R for the bottom 3 joints (yaw, shoulder, elbow) as they can produce up to 12 kg-cm of torque with a 6v supply, which is necessary for the base to hold all of the weight above it and when extended. The wrist and claw carry much less, so they use smaller MG90S servos; they are also lighter than the MG996R (~42 grams less), which leaves more possible payload capacity and less overall stress on shoulder, elbow, and yaw. 

**Electrical** - An Arduino Uno is the controller. It's powered over USB and sends a control pulse to each servo from its respective pin on its signal wire. The three MG996R servos (yaw, shoulder, elbow) do the heavy lifting, and two MG90S micro servos handle the wrist and claw. The servos can draw several amps together, which is far more than the Uno can supply, so they run off a separate 6 V 5 A supply with a kill switch. The power supply connects to a barrel jack adapter to split into positive and negative, and those separate wires connect to their own respective lever connectors, which are the supply and ground for all five servos. A 1000 µF capacitor connects to both the negative and positive lever connectors, smoothing out voltage dips from the power source to reduce unwanted jitter.  

**Firmware** - The firmware is written in C++ in the Arduino IDE and uses the Servo and EEPROM libraries. Currently being worked on with the help of a friend and artificial intelligence. 


## Status

Designed on Onshape. 3-d printed through an online company. When the assembly began, a major problem was that the parts did not fit with the base servo horns the servos came with, so I re-CADed the servo-horn fittings to match the screw holes (25t, 20cm -> 25t, 25cm for MG996R and 20t, 15cm -> 20t, 20cm for MG90S). Tested and was able to move all the joints successfully after new servo horns were printed. Realized the claw couldn't pick up much with straight fingers, so I redesigned the fingers to curve into each other with serrated teeth; currently testing that design in action. 

## Materials

**Electronics**
- Arduino Uno R3 (or Elegoo Uno) and USB cable
- 3 × MG996R servos (base, shoulder, elbow)
- 2 × MG90S servos (wrist, claw)
- 6 V 5 A power supply
- Barrel jack to screw terminal adapter
- 4 × 5-hole lever connectors
- 1000 µF capacitor
- On/off switch (5 A or more)
- Push button and breadboard
- Jumper wires
- 20 AWG red and black wire

**Mechanical**
- 3D-printed parts: base, turret, bracket, upper arm, forearm, palm, 2 fingers, 3 ball stands
- 3 × 25T servo discs, 25 mm (big servos)
- M2, M3, and M4 screws, nuts, and washers
- M3 lock nut (claw pivot)
- 4 × #6 wood screws (base to board)
- Wood board, about 18 × 12 in
- Rubber strip for the claw grips
- Cable ties

**task**
- 3 balls: about 25, 40, and 60 mm
- Shallow tray, about 130 × 130 mm

**Tools**
- Screwdrivers, wire strippers, calipers, drill

## Repository

- `firmware/`: Arduino sketch
- `cad/stl/`: printable parts
- `cad/dxf/`: 2D profiles used in Onshape
- `media/`: animations of the CAD model
- `docs/`: build notes (parts, wiring, printing, calibration) and the design parameters

## Acknowledgments

I used Claude, an AI assistant from Anthropic, to assist with writing the Arduino firmware, organizing this GitHub repository, and helping with build notes.
I completed this build alongside an undergraduate friend from Purdue, Declan West. 
