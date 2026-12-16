/*
  desk_arm.ino  -  small 5-servo desk arm for the Elegoo UNO R3
  Generated from the same numbers as the 3D model (spec.js) - change the numbers in the "YOUR ARM" block if your Onshape model differs.

  WHAT IT DOES
    * Moves five hobby servos smoothly (yaw, shoulder, elbow, wrist, claw).
    * Turns a point in space (distance r, height z, turn angle yaw) into servo angles: this is "inverse kinematics".
    * Picks up three balls of different sizes, one at a time, and drops each into a tray - all by itself, when you press the button.
    * Has a text console on the Serial Monitor (115200 baud) for calibrating each servo. Type ?  and press Enter to see the commands.

  WIRING (all servo grounds must be joined to the Uno GND; servos get power from a separate 6 V supply, NEVER from the Uno 5 V pin)
    D3 yaw servo | D5 shoulder | D6 elbow | D9 wrist | D10 claw | D2 start button to GND | D13 on-board LED
*/
#include <Servo.h>
#include <EEPROM.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

// ===================== YOUR ARM (millimetres) - these must match your Onshape model =====================
const float H0 = 71.85f;   // height of the shoulder axle above the board
const float L1 = 95.0f;   // shoulder axle  -> elbow axle
const float L2 = 95.0f;   // elbow axle     -> wrist axle
const float L3 = 92.0f;   // wrist axle     -> centre of a ball held in the claw (claw pointing straight down)

// ===================== THE TASK =====================
const float R_STATION = 150.0f;     // distance from the yaw axle to every ball stand and to the tray
const float Z_GRASP   = 34.0f;     // height of a ball's centre while it sits on its stand
const float Z_TRAVEL  = 80.0f;     // height of the open claw while it swings between stands
const float Z_CARRY   = 70.0f;     // height of a ball while it is carried
const float Z_DROP    = 85.0f;     // height of a ball above the tray when it is released
const float BASKET_YAW = 75.0f;   // degrees (positive = to the left, seen from above)
const float HOME_YAW = 0.0f, HOME_R = 130.0f, HOME_Z = 90.0f;
const float GRIP_OPEN = 28.0f;       // claw angle used when approaching a ball (degrees from fully closed)

struct Ball { const char* name; float yaw; float hold; };   // hold = claw angle that squeezes this ball firmly
const Ball BALLS[3] = {
  { "small", -60.0f, -2.7f },
  { "medium", -20.0f, 4.2f },
  { "large", 20.0f, 14.0f }
};
const uint8_t ORDER[3] = { 2, 1, 0 };   // large first: it is the one nearest the tray, so nothing is ever carried over another ball

const float V_FAST = 100.0f, V_SLOW = 30.0f;   // tip speed in mm per second
const float W_YAW = 45.0f;                   // maximum turning speed in degrees per second
const float T_GRIP = 0.8f;                  // seconds the claw takes to open or close

// ===================== SAFETY LIMITS =====================
// Every joint angle below is measured from the "L pose" (upper arm vertical, forearm horizontal, claw pointing down).
const float LIM_LO[5] = { -90.0f, -55.0f, -10.0f, -30.0f, -6.0f };   // yaw, shoulder, elbow, wrist, claw
const float LIM_HI[5] = {  90.0f, 0.0f, 75.0f, 35.0f, 42.0f };
const float R_MIN = 125.0f, R_MAX = 190.0f, Z_MIN = 28.0f, Z_MAX = 92.0f;   // the part of the table the arm was collision-tested in
const float GRIP_MAX_NEAR = 30.0f;   // claw may not open wider than this

// ===================== PINS =====================
const uint8_t PIN_SERVO[5] = { 3, 5, 6, 9, 10 };
const uint8_t PIN_BTN = 2, PIN_LED = 13;
enum { J_YAW, J_SH, J_EL, J_WR, J_GR };
const char* JNAME[5] = { "yaw", "shoulder", "elbow", "wrist", "claw" };

// ===================== CALIBRATION (saved in EEPROM) =====================
struct Cal { int16_t centre; float usPerDeg; int8_t dir; };
struct Store { uint16_t magic; Cal c[5]; };
const uint16_t MAGIC = 0xA7E1;
Cal cal[5];
void defaultCal() {
  for (uint8_t i = 0; i < 5; i++) { cal[i].centre = 1500; cal[i].usPerDeg = 10.0f; cal[i].dir = 1; }
}
void saveCal()  { Store s; s.magic = MAGIC; for (uint8_t i = 0; i < 5; i++) s.c[i] = cal[i]; EEPROM.put(0, s); Serial.println(F("saved")); }
void loadCal()  { Store s; EEPROM.get(0, s); if (s.magic == MAGIC) { for (uint8_t i = 0; i < 5; i++) cal[i] = s.c[i]; Serial.println(F("loaded")); } else Serial.println(F("nothing saved yet - using defaults")); }

// ===================== SERVOS =====================
Servo servo[5];
bool attached = false;
float ang[5] = { 0, 0, 0, 0, 0 };    // the angle each joint is currently told to hold (degrees from the L pose)
int usOf(uint8_t j, float deg) {
  float us = cal[j].centre + cal[j].dir * cal[j].usPerDeg * deg;
  if (us < 600) us = 600; if (us > 2400) us = 2400;       // never ask a servo for a crazy pulse
  return (int)(us + 0.5f);
}
void writeJoint(uint8_t j, float deg) {
  if (deg < LIM_LO[j]) deg = LIM_LO[j];
  if (deg > LIM_HI[j]) deg = LIM_HI[j];
  ang[j] = deg;
  if (attached) servo[j].writeMicroseconds(usOf(j, deg));
}
void attachAll() {                                   // start every servo at the pulse for its current angle, so nothing jumps
  for (uint8_t j = 0; j < 5; j++) { servo[j].writeMicroseconds(usOf(j, ang[j])); servo[j].attach(PIN_SERVO[j], 500, 2500); }
  attached = true;
}
void detachAll() { for (uint8_t j = 0; j < 5; j++) servo[j].detach(); attached = false; }

// ===================== KINEMATICS =====================
const float D2R = 0.017453292f, R2D = 57.295779f;
// Target: claw centre at distance r, height z, turned yaw degrees, claw pointing straight down.
// Returns false if the target cannot be reached inside the joint limits.
bool solve(float yaw, float r, float z, float out[4]) {
  float wx = r;                       // wrist axle is straight above the target (claw points down) ...
  float wz = z + L3;                  // ... and L3 higher
  float dx = wx, dz = wz - H0, D = sqrt(dx * dx + dz * dz);
  if (D > L1 + L2 - 1.0f || D < fabs(L1 - L2) + 1.0f) return false;
  float cb = (L1 * L1 + D * D - L2 * L2) / (2.0f * L1 * D);   // law of cosines: angle between the shoulder->wrist line and the upper arm
  if (cb > 1.0f) cb = 1.0f; if (cb < -1.0f) cb = -1.0f;
  float a1 = atan2(dz, dx) + acos(cb);                         // upper arm angle above horizontal ("elbow up" solution)
  float ex = L1 * cos(a1), ez = L1 * sin(a1);
  float a2 = atan2(dz - ez, dx - ex);                          // forearm angle above horizontal
  float a3 = -90.0f * D2R;                                     // claw angle (straight down)
  out[0] = yaw;
  out[1] = a1 * R2D - 90.0f;                                   // shoulder, from the L pose
  out[2] = (a2 - a1) * R2D + 90.0f;                            // elbow
  out[3] = (a3 - a2) * R2D + 90.0f;                            // wrist
  for (uint8_t j = 0; j < 4; j++) if (out[j] < LIM_LO[j] - 0.01f || out[j] > LIM_HI[j] + 0.01f) return false;
  return true;
}
// the opposite direction (used to know where the claw is when a move starts)
void forward(const float a[4], float &r, float &z) {
  float a1 = (a[1] + 90.0f) * D2R, a2 = a1 + (a[2] - 90.0f) * D2R, a3 = a2 + (a[3] - 90.0f) * D2R;
  r = L1 * cos(a1) + L2 * cos(a2) + L3 * cos(a3);
  z = H0 + L1 * sin(a1) + L2 * sin(a2) + L3 * sin(a3);
}
float curYaw() { return ang[J_YAW]; }

// ===================== SMOOTH MOVES =====================
bool abortRequested = false;
void checkAbort() { if (Serial.available()) { while (Serial.available()) Serial.read(); abortRequested = true; } }
float smooth(float s) { return s * s * (3.0f - 2.0f * s); }    // starts and stops gently: speed is zero at both ends

bool inZone(float r, float z) { return r >= R_MIN && r <= R_MAX && z >= Z_MIN && z <= Z_MAX; }

// move the claw centre in a straight line (in r, z) while turning, in a time set by the distance and speed
bool go(float yaw, float r, float z, float speed) {   // (r, z, yaw) must be inside the tested zone, see inZone()
  float a0[4] = { ang[0], ang[1], ang[2], ang[3] }, r0, z0; forward(a0, r0, z0);
  float y0 = a0[0];
  if (!inZone(r, z)) { Serial.println(F("target is outside the tested zone")); return false; }
  float arc = fabs(yaw - y0) * D2R * (r0 + r) * 0.5f;
  float dist = sqrt(arc * arc + (r - r0) * (r - r0) + (z - z0) * (z - z0));
  float dur = dist / speed; float dy = fabs(yaw - y0) / W_YAW; if (dy > dur) dur = dy; if (dur < 0.25f) dur = 0.25f;
  float tmp[4];
  for (uint8_t k = 0; k <= 10; k++) {                    // check the whole path BEFORE moving
    float s = k / 10.0f;
    if (!solve(y0 + (yaw - y0) * s, r0 + (r - r0) * s, z0 + (z - z0) * s, tmp)) { Serial.println(F("path leaves the reachable zone")); return false; }
  }
  unsigned long t0 = millis(), n = 0;
  while (true) {
    float t = (millis() - t0) / 1000.0f; if (t > dur) t = dur;
    float s = smooth(t / dur);
    if (solve(y0 + (yaw - y0) * s, r0 + (r - r0) * s, z0 + (z - z0) * s, tmp)) { for (uint8_t j = 0; j < 4; j++) writeJoint(j, tmp[j]); }
    if (t >= dur) break;
    checkAbort(); if (abortRequested) return false;
    delay(20);                                           // 50 updates per second
    n++;
  }
  return true;
}
bool gripTo(float deg) {                                 // open or close the claw gradually
  if (deg > GRIP_MAX_NEAR) deg = GRIP_MAX_NEAR;
  float g0 = ang[J_GR]; unsigned long t0 = millis();
  while (true) {
    float t = (millis() - t0) / 1000.0f; if (t > T_GRIP) t = T_GRIP;
    writeJoint(J_GR, g0 + (deg - g0) * smooth(t / T_GRIP));
    if (t >= T_GRIP) break;
    checkAbort(); if (abortRequested) return false;
    delay(20);
  }
  return true;
}
bool pause(unsigned ms) { unsigned long t0 = millis(); while (millis() - t0 < ms) { checkAbort(); if (abortRequested) return false; delay(5); } return true; }

// ===================== THE TASK =====================
bool goHome(float speed) { return go(HOME_YAW, HOME_R, HOME_Z, speed); }
bool pickAndPlace(const Ball &b) {
  Serial.print(F("-- ")); Serial.print(b.name); Serial.println(F(" ball"));
  return go(b.yaw, R_STATION, Z_TRAVEL, V_FAST)        // swing over the stand with the claw open
      && gripTo(GRIP_OPEN)
      && go(b.yaw, R_STATION, Z_GRASP, V_SLOW)         // lower the open claw around the ball
      && gripTo(b.hold) && pause(300)                  // close: the claw is told to close a little PAST the ball, which is what makes the grip force
      && go(b.yaw, R_STATION, Z_CARRY, V_SLOW)         // lift it clear of the stand
      && go(BASKET_YAW, R_STATION, Z_CARRY, V_FAST)    // swing to the tray (pure turn: r and z stay the same)
      && go(BASKET_YAW, R_STATION, Z_DROP, V_SLOW)
      && gripTo(GRIP_OPEN) && pause(300);              // let go: the ball falls into the tray
}
void runTask() {
  abortRequested = false; digitalWrite(PIN_LED, HIGH);
  bool ok = gripTo(GRIP_OPEN) && goHome(V_FAST);
  for (uint8_t i = 0; ok && i < 3; i++) ok = pickAndPlace(BALLS[ORDER[i]]);
  ok = ok && goHome(V_FAST);
  Serial.println(ok ? F("DONE") : F("STOPPED"));
  digitalWrite(PIN_LED, LOW);
}

// ===================== CONSOLE =====================
void printState() {
  for (uint8_t j = 0; j < 5; j++) {
    Serial.print(JNAME[j]); Serial.print(F(": angle ")); Serial.print(ang[j], 1);
    Serial.print(F(" deg, pulse ")); Serial.print(usOf(j, ang[j]));
    Serial.print(F(" us | centre ")); Serial.print(cal[j].centre);
    Serial.print(F(" us, ")); Serial.print(cal[j].usPerDeg, 2); Serial.print(F(" us/deg, dir ")); Serial.println(cal[j].dir);
  }
  float a[4] = { ang[0], ang[1], ang[2], ang[3] }, r, z; forward(a, r, z);
  Serial.print(F("claw centre: r ")); Serial.print(r, 1); Serial.print(F(" mm, z ")); Serial.print(z, 1); Serial.print(F(" mm, yaw ")); Serial.println(ang[0], 1);
}
void help() {
  Serial.println(F("a            switch the servos on (hold the arm in the L pose first!)"));
  Serial.println(F("x            switch the servos off (arm goes limp)"));
  Serial.println(F("p            print angles, pulses and where the claw is"));
  Serial.println(F("j J deg      move joint J (0 yaw, 1 shoulder, 2 elbow, 3 wrist, 4 claw) to deg from the L pose"));
  Serial.println(F("u J us       send joint J a raw pulse in microseconds (for lining up the horn)"));
  Serial.println(F("c J us       set the centre pulse of joint J (the pulse that gives 0 degrees)"));
  Serial.println(F("s J value    set microseconds per degree of joint J (default 10)"));
  Serial.println(F("d J 1|-1     set the direction of joint J"));
  Serial.println(F("save / load  keep or recall the calibration in EEPROM"));
  Serial.println(F("g r z yaw    go to a point (mm, mm, degrees) with the claw pointing down"));
  Serial.println(F("grip deg     set the claw angle"));
  Serial.println(F("home         go to the home pose"));
  Serial.println(F("run          do the whole pick-and-place (same as the button)"));
  Serial.println(F("any key stops a move in progress"));
}
char line[48]; uint8_t nline = 0;
// (the Uno's sscanf cannot read decimals, so the line is split by hand)
void handle(char *s) {
  char *cmd = strtok(s, " ");
  if (!cmd) return;
  float v[3] = { 0, 0, 0 }; uint8_t n = 0; char *tok;
  while (n < 3 && (tok = strtok(NULL, " ")) != NULL) v[n++] = atof(tok);
  float a = v[0], b = v[1], c = v[2];
  uint8_t j = (a >= 0 && a < 5) ? (uint8_t)a : 255;
  abortRequested = false;
  if (!strcmp(cmd, "?")) help();
  else if (!strcmp(cmd, "a")) { attachAll(); Serial.println(F("servos on")); }
  else if (!strcmp(cmd, "x")) { detachAll(); Serial.println(F("servos off")); }
  else if (!strcmp(cmd, "p")) printState();
  else if (!strcmp(cmd, "j") && n >= 2 && j < 5) { writeJoint(j, b); printState(); }
  else if (!strcmp(cmd, "u") && n >= 2 && j < 5 && attached) { servo[j].writeMicroseconds((int)b); Serial.println(F("ok")); }
  else if (!strcmp(cmd, "c") && n >= 2 && j < 5) { cal[j].centre = (int)b; writeJoint(j, ang[j]); Serial.println(F("ok")); }
  else if (!strcmp(cmd, "s") && n >= 2 && j < 5 && b > 3.0f && b < 20.0f) { cal[j].usPerDeg = b; writeJoint(j, ang[j]); Serial.println(F("ok")); }
  else if (!strcmp(cmd, "d") && n >= 2 && j < 5) { cal[j].dir = (b < 0) ? -1 : 1; writeJoint(j, ang[j]); Serial.println(F("ok")); }
  else if (!strcmp(cmd, "save")) saveCal();
  else if (!strcmp(cmd, "load")) loadCal();
  else if (!strcmp(cmd, "g") && n >= 3) { if (!attached) Serial.println(F("send a first")); else go(c, a, b, V_SLOW); printState(); }
  else if (!strcmp(cmd, "grip") && n >= 1) { if (!attached) Serial.println(F("send a first")); else gripTo(a); }
  else if (!strcmp(cmd, "home")) { if (!attached) Serial.println(F("send a first")); else goHome(V_SLOW); }
  else if (!strcmp(cmd, "run")) { if (!attached) Serial.println(F("send a first")); else runTask(); }
  else Serial.println(F("? for help"));
}

// ===================== SETUP AND LOOP =====================
void setup() {
  pinMode(PIN_BTN, INPUT_PULLUP); pinMode(PIN_LED, OUTPUT);
  Serial.begin(115200);
  defaultCal(); loadCal();
  Serial.println(F("desk arm ready. Hold the arm in the L pose, then type  a  (or press the button)."));
  Serial.println(F("type ?  for the list of commands."));
}
bool btnWasDown = false;
void loop() {
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == '\n' || ch == '\r') { if (nline) { line[nline] = 0; handle(line); nline = 0; } }
    else if (nline < sizeof(line) - 1) line[nline++] = ch;
  }
  bool down = (digitalRead(PIN_BTN) == LOW);
  if (down && !btnWasDown) {                            // button pressed
    delay(30);                                          // ignore contact bounce
    if (digitalRead(PIN_BTN) == LOW) {
      if (!attached) { attachAll(); delay(800); goHome(V_SLOW); }
      else runTask();
    }
  }
  btnWasDown = down;
  digitalWrite(PIN_LED, attached ? HIGH : (millis() / 500) % 2);   // blinking = servos off, steady = servos on
}
