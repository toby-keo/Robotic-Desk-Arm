/* spec.js - single source of truth for the "Desk Arm" design (units: mm, degrees, grams unless noted).
   World frame: X right, Y forward, Z up, board top surface is z = 0, yaw axis is the Z axis.
   The arm is modelled in its "L pose" (zero pose): upper arm vertical, forearm horizontal pointing
   forward (+Y), gripper pointing straight down. All servos are at 1500 us in that pose. */
(function (root, factory) {
  if (typeof module === 'object' && module.exports) module.exports = factory();
  else root.SPEC = factory();
})(typeof self !== 'undefined' ? self : this, function () {
  'use strict';
  var D2R = Math.PI / 180, R2D = 180 / Math.PI;
  var S = {};

  /* ------------------------------------------------------------------ servos (TYPICAL values: measure yours!) */
  S.SERVO = {
    std: {
      id: 'std', name: 'MG996R (standard size, metal gear)',
      L: 40.7, W: 19.7,            // body length / width
      earSpan: 54, earT: 2.5,      // overall length incl. mounting ears, ear thickness
      holeSpan: 49.5, holeAcross: 10, holeD: 4.5,   // ear hole spacing along L, across W, hole diameter
      below: 28.0,                 // bottom of case to the UNDERSIDE of the ears
      above: 6.9,                  // top of ears to top of case
      hornSeat: 9.9,               // top of ears to the seat where the horn sits (top of the round boss)
      hornT: 3.0,                  // horn thickness (flat part)
      splineH: 2.5, splineD: 6.0, bossD: 13,
      shaftOff: 10.0,              // shaft is this far from the middle of the body, along L
      hornD: 24, hornPCD: 19, hornHoleD: 2.0, centerAccess: 8.0,
      mass: 55, stallKgcm: 11, stallA: 2.5, runA: 0.9
    },
    micro: {
      id: 'micro', name: 'MG90S / SG90 (micro, 9 g class)',
      L: 22.8, W: 12.2,
      earSpan: 32.5, earT: 2.0,
      holeSpan: 27.8, holeAcross: 0, holeD: 2.0,
      below: 16.5, above: 4.3, hornSeat: 7.0, hornT: 2.0,
      splineH: 2.9, splineD: 4.8, bossD: 9,
      shaftOff: 5.4,
      hornD: 16, hornPCD: 14, hornHoleD: 1.8, centerAccess: 5.5,
      mass: 13.4, stallKgcm: 2.2, stallA: 0.7, runA: 0.25
    }
  };
  var SRV = S.SERVO;

  /* ------------------------------------------------------------------ design parameters */
  S.P = {
    clr: 0.35,                     // printer clearance added each side of windows
    board: { x: 457, y: 305, t: 12, axisFromBack: 95, mass: 1200 },   // 18 x 12 in plywood/MDF
    base: { size: 100, h: 34, plateT: 6, wallT: 4, cornerR: 6, screwAt: 43, screwD: 3.6, postD: 9 },
    turret: { R: 58, T: 8, hornClr: 0.6, pocketR: 13.5, tiltPostR: 48, tiltPostD: 8, tiltPostAngles: [90, 210, 330], tiltGap: 0.5, pegAboveBase: 4.5, boltHeadDepth: 3.2 },
    bracket: { flangeT: 5, wallT: 5, margin: 8, backPad: 4, clearUnderServo: 2, boltY: [-35, 15], boltNear: 10, boltFarFromEnd: 8 },
    links: { L1: 95, L2: 95, wristSpacer: 10 },
    plates: { t1: 5, t2: 4, t3: 3, tf: 8 },   // upper arm, forearm, palm, finger layer thickness
    // gear-coupled claw
    grip: {
      m: 1.5, N: 20, alpha: 20, backlash: 0.3,   // module, teeth in the full gear, pressure angle, total backlash
      pivotV: 15,                                // each pivot sits +-15 mm from the centre line (= pitch radius)
      uP: 28,                                    // pivot line distance from the wrist axis
      uC: 64,                                    // grasp centre distance from the pivot line
      barHalf: 4, barLen: 74,                    // finger bar half width (pad face is 4 mm inside the pivot), length
      hubR: 11,
      openDeg: 28, maxDeg: 42,                   // "open" angle used by firmware, and mechanical end of gear sector
      palmHalfV: 27
    },
    ball: { sizes: [25, 40, 60], names: ['S', 'M', 'L'], graspZ: 34, mass: [8, 2.7, 25] },
    station: { radius: 150, yawDeg: [-60, -20, 20], basketYawDeg: 75 }
  };
  var P = S.P;
  P.grip.pitchR = P.grip.m * P.grip.N / 2;              // 15 mm
  P.grip.L3 = P.grip.uP + P.grip.uC;                    // wrist axis -> grasp centre distance
  S.L3 = P.grip.L3;

  /* ------------------------------------------------------------------ lateral (X) stack of plates and servos */
  // joint(): given the fixed plate interval F=[lo,hi] and the servo mounting choice, find everything on the X axis.
  //   h = +1 / -1 : which way the horn (output shaft) points along X
  //   type 'U' : ear underside rests on the horn-side face of the plate (ears stick out toward the horn)
  //   type 'T' : ear top face rests against the far face of the plate (servo pushed through the window from behind)
  function joint(F, tM, srv, h, type) {
    var faceHorn = h > 0 ? F[1] : F[0], faceBack = h > 0 ? F[0] : F[1];
    var under, top;
    if (type === 'U') { under = faceHorn; top = faceHorn + h * srv.earT; }
    else { top = faceBack; under = faceBack - h * srv.earT; }
    var caseTop = top + h * srv.above, seat = top + h * srv.hornSeat, hornTop = seat + h * srv.hornT, bodyEnd = under - h * srv.below;
    function iv(a, b) { return a < b ? [a, b] : [b, a]; }
    return {
      h: h, type: type, srv: srv,
      under: under, top: top, caseTop: caseTop, seat: seat, hornTop: hornTop, bodyEnd: bodyEnd,
      flange: iv(under, top), body: iv(under, bodyEnd), caseUp: iv(top, caseTop),
      horn: iv(seat, hornTop), M: iv(hornTop, hornTop + h * tM), gapToM: Math.abs(hornTop - faceHorn)
    };
  }
  S.joint = joint;

  // cfg = [ {h,type} for S, E, W, G ]. Returns intervals (before centring) and the shift that centres the grasp at X=0.
  S.stack = function (cfg) {
    var pl = P.plates, wall = [0, P.bracket.wallT];
    var S1 = joint(wall, pl.t1, SRV.std, cfg[0].h, cfg[0].type);
    var E1 = joint(S1.M, pl.t2, SRV.std, cfg[1].h, cfg[1].type);
    var W1 = joint(E1.M, pl.t3, SRV.micro, cfg[2].h, cfg[2].type);
    // the palm is held away from the wrist horn by a printed boss (wristSpacer) so the whole gripper clears the forearm layer
    var ws = P.links.wristSpacer || 0, hw = cfg[2].h;
    W1.horn2 = W1.M.slice();                                           // [hornTop, hornTop + t3] before spacing
    W1.palmNear = W1.hornTop + hw * ws;
    W1.M = hw > 0 ? [W1.hornTop + ws, W1.hornTop + ws + pl.t3] : [W1.hornTop - ws - pl.t3, W1.hornTop - ws];
    var G1 = joint(W1.M, pl.tf, SRV.micro, cfg[3].h, cfg[3].type);
    var xg = (G1.M[0] + G1.M[1]) / 2;
    return { S: S1, E: E1, W: W1, G: G1, wall: wall, xGrasp: xg, shift: -xg, cfg: cfg };
  };
  function shiftIv(iv, s) { return [iv[0] + s, iv[1] + s]; }
  S.shifted = function (st, shiftX) {      // all intervals moved by shiftX (default: grasp mid-plane to x = 0)
    var s = (shiftX === undefined ? st.shift : shiftX), out = { wall: shiftIv(st.wall, s), cfg: st.cfg, shift: s, xGrasp: st.xGrasp + s };
    ['S', 'E', 'W', 'G'].forEach(function (k) {
      var j = st[k], o = { h: j.h, type: j.type, srv: j.srv };
      ['under', 'top', 'caseTop', 'seat', 'hornTop', 'bodyEnd'].forEach(function (f) { o[f] = j[f] + s; });
      ['flange', 'body', 'caseUp', 'horn', 'M'].forEach(function (f) { o[f] = shiftIv(j[f], s); });
      o.gapToM = j.gapToM; if (j.palmNear !== undefined) { o.palmNear = j.palmNear + s; o.horn2 = shiftIv(j.horn2, s); } out[k] = o;
    });
    return out;
  };

  /* ------------------------------------------------------------------ heights and derived layout */
  S.layout = function (cfg, shiftX) {
    var st = S.shifted(S.stack(cfg), shiftX), b = P.base, t = P.turret, br = P.bracket, y = SRV.std, m = SRV.micro;
    var L = { st: st, cfg: cfg };
    // yaw servo: ears rest on the top of the base plate, shaft up
    L.zBaseTop = b.h;
    L.zYawEarTop = b.h + y.earT;
    L.zYawSeat = b.h + y.earT + y.hornSeat;           // top of boss = bottom of horn
    L.zYawHornTop = L.zYawSeat + y.hornT;
    L.zTurretUnder = L.zYawSeat + t.hornClr;
    L.zTurretPocket = L.zYawHornTop + 0.2;             // pocket ceiling (horn is screwed up into this)
    L.zTurretTop = L.zTurretUnder + t.T;
    L.zFlangeTop = L.zTurretTop + br.flangeT;
    L.H0 = L.zFlangeTop + br.clearUnderServo + y.W / 2;   // shoulder axis height above the board
    L.L1 = P.links.L1; L.L2 = P.links.L2; L.L3 = S.L3;
    L.yElbow = 0; L.zElbow = L.H0 + L.L1;
    L.yWrist = L.L2; L.zWrist = L.zElbow;
    L.yGrasp0 = L.yWrist; L.zGrasp0 = L.zWrist - L.L3;
    L.uprightHeight = L.H0 + L.L1 + L.L2 + L.L3 + 10 + P.board.t;   // straight up, gripper pointing up, +board
    L.xGrasp = st.xGrasp;                                  // lateral offset of the grasp point from the yaw plane
    return L;
  };

  /* ------------------------------------------------------------------ gear / claw maths */
  var G = P.grip;
  G.rb = G.pitchR * Math.cos(G.alpha * D2R);
  G.ra = G.pitchR + G.m; G.rf = G.pitchR - 1.25 * G.m;
  G.pitchAngDeg = 360 / G.N;
  function inv(b) { return Math.tan(b) - b; }
  // half angular width of a tooth at radius r (radians)
  S.toothHalfAngle = function (r) {
    var tp = Math.PI * G.m / 2 - G.backlash / 4;           // each gear gives up a quarter of the total backlash
    var rr = Math.max(r, G.rb), beta = Math.acos(G.rb / rr);
    return tp / (2 * G.pitchR) + inv(G.alpha * D2R) - inv(beta);
  };
  // pad line of a finger rotated by phi (rad, opening positive): v = r + u*tan(phi) - w/cos(phi)  (u from pivot line)
  S.clawContact = function (R, phi0) {
    // find phi so the pad lines are tangent to a ball of radius R centred uC from the pivot line:  R = r cos(phi) - w + uC sin(phi)
    var r = G.pivotV, w = G.barHalf, uc = G.uC, lo = 0, hi = 80 * D2R, f = function (p) { return r * Math.cos(p) - w + uc * Math.sin(p) - R; };
    if (f(0) > 0) return { phi: 0, ok: false, note: 'ball too small for the closed claw' };
    for (var i = 0; i < 60; i++) { var mid = (lo + hi) / 2; if (f(mid) > 0) hi = mid; else lo = mid; }
    var phi = (lo + hi) / 2;
    return { phi: phi * R2D, ok: true, tanPhi: Math.tan(phi), muNeeded: Math.tan(phi),
             contactU: uc - R * Math.sin(phi) };
  };
  S.gripForceN = function (servoKgcm, R) {            // contact force per finger when the servo holds at fraction 1 of stall
    var c = S.clawContact(R); if (!c.ok) return 0;
    var tau = servoKgcm * 9.80665 / 100;                // N*m
    var phi = c.phi * D2R;
    // contact point on pad line: distance from pivot along the finger ~ contactU/cos? use lever arm = distance from pivot to contact point
    var cu = c.contactU, cv = G.pivotV - 0;              // contact at (cu, pad v)
    var padV = G.pivotV + cu * Math.tan(phi) - G.barHalf / Math.cos(phi);
    var lever = Math.hypot(cu, padV - G.pivotV) / 1000;   // m
    return tau / lever;
  };

  /* ------------------------------------------------------------------ kinematics (planar angles are absolute, from +Y toward +Z) */
  S.DEFAULT_CFG = [{ h: 1, type: 'U' }, { h: -1, type: 'U' }, { h: 1, type: 'U' }, { h: -1, type: 'U' }];   // chosen by the collision search
  S.limits = {
    yaw: [-90, 90],
    a1: [35, 90],                // upper arm angle from horizontal (90 = vertical)
    delta: [15, 100],            // elbow bend = a1 - a2
    eps: [-120, -55],            // wrist = a3 - a2
    grip: [-6, 42]
  };
  // the part of the table the arm is tested in: vertical gripper, every yaw (collision-checked on the model)
  S.safeZone = { r: [125, 190], z: [28, 92], gripMax: 30 };
  S.fk = function (L, q) {
    var a1 = q.a1 * D2R, a2 = q.a2 * D2R, a3 = q.a3 * D2R;
    var el = [L.L1 * Math.cos(a1), L.H0 + L.L1 * Math.sin(a1)];
    var wr = [el[0] + L.L2 * Math.cos(a2), el[1] + L.L2 * Math.sin(a2)];
    var gr = [wr[0] + L.L3 * Math.cos(a3), wr[1] + L.L3 * Math.sin(a3)];
    var d = L.xGrasp || 0, psi = (q.yaw || 0) * D2R;
    function toWorld(p) { return [d * Math.cos(psi) - p[0] * Math.sin(psi), d * Math.sin(psi) + p[0] * Math.cos(psi), p[1]]; }
    return { elbow: toWorld(el), wrist: toWorld(wr), grasp: toWorld(gr), planar: { el: el, wr: wr, gr: gr } };
  };
  // target grasp centre (X,Y,Z), gripper pitch a3 (deg, -90 = straight down). Returns null if out of reach.
  S.ik = function (L, X, Y, Z, a3deg, opts) {
    opts = opts || {};
    var a3 = (a3deg === undefined ? -90 : a3deg) * D2R, d = L.xGrasp || 0;
    var rho = Math.hypot(X, Y);
    if (rho < Math.abs(d) + 1e-6) return null;
    var r = Math.sqrt(rho * rho - d * d);
    var psi = Math.atan2(-X, Y) + Math.atan2(d, r);
    var wx = r - L.L3 * Math.cos(a3), wz = Z - L.L3 * Math.sin(a3);
    var dx = wx, dz = wz - L.H0, D = Math.hypot(dx, dz);
    var L1 = L.L1, L2 = L.L2;
    if (D > L1 + L2 - 1 || D < Math.abs(L1 - L2) + 1) return null;
    var cb = (L1 * L1 + D * D - L2 * L2) / (2 * L1 * D);
    var beta = Math.acos(Math.max(-1, Math.min(1, cb)));
    var a1 = Math.atan2(dz, dx) + beta;                      // elbow up
    var ex = L1 * Math.cos(a1), ez = L1 * Math.sin(a1);
    var a2 = Math.atan2(dz - ez, dx - ex);
    var q = { yaw: psi * R2D, a1: a1 * R2D, a2: a2 * R2D, a3: a3 * R2D };
    q.delta = q.a1 - q.a2; q.eps = q.a3 - q.a2;
    q.ok = S.inLimits(q);
    return q;
  };
  S.inLimits = function (q) {
    var l = S.limits;
    return q.yaw >= l.yaw[0] && q.yaw <= l.yaw[1] && q.a1 >= l.a1[0] && q.a1 <= l.a1[1] &&
           q.delta >= l.delta[0] && q.delta <= l.delta[1] && q.eps >= l.eps[0] && q.eps <= l.eps[1];
  };
  // joint angle relative to the L pose -> servo "degrees from centre"
  S.relAngles = function (q) {
    return { yaw: q.yaw, sh: q.a1 - 90, el: q.a2 - q.a1 + 90, wr: (q.a3 - q.a2) + 90 };
  };
  S.fromRel = function (r) {          // inverse of relAngles
    var a1 = r.sh + 90, a2 = r.el + a1 - 90, a3 = r.wr - 90 + a2;
    return { yaw: r.yaw, a1: a1, a2: a2, a3: a3, delta: a1 - a2, eps: a3 - a2 };
  };

  /* ------------------------------------------------------------------ stations */
  S.stationXY = function (yawDeg, radius) {
    var p = yawDeg * D2R; return [-radius * Math.sin(p), radius * Math.cos(p)];
  };

  /* ------------------------------------------------------------------ electrical */
  S.power = function () {
    var run = 3 * SRV.std.runA + 2 * SRV.micro.runA, stall = 3 * SRV.std.stallA + 2 * SRV.micro.stallA;
    return { runningA: run, stallA: stall, recommendedSupplyA: 5, supplyV: 6 };
  };

  S.D2R = D2R; S.R2D = R2D;
  return S;
});
