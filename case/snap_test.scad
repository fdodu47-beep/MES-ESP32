// Snap-fit test pieces for the MES pro console (mes_console.scad) – DoeKlong
// Prints in about an hour in PETG, black, no supports. Three parts on one plate:
//  1. encoder strip: a piece of panel (3 mm) with the 8Encoder cut-out. A 1.3 mm lip at the top stops the unit
//     (its top then sits 1 mm below the panel surface), four sprung hooks on the long sides click under its bottom.
//     Each arm starts 1 mm under the surface (a hidden slot round it), so the short 8 mm unit still gets soft hooks.
//     Push the unit in from below until it clicks; to take it out, bend the hooks outwards from below.
//     No hooks at the ends: the Grove plug is on the left end, a pocket under the panel gives it room.
//  2. wall piece: 40 mm of the front wall of the tray with a blind notch on the inside (nothing visible outside).
//  3. panel corner: 40 mm of the panel edge with a sprung tongue under it; it clicks into the notch of the wall.
//     In the console a slot in the floor would let a screwdriver press the tongue to open it.
// Parts: part = "all" (print layout) | "strip" | "wall" | "corner" | "assembly"
// Tune enc_body (unit height without knobs) and the hook/tongue values if the test does not click or is too tight.

part = "assembly";

/* [8Encoder] */
enc_w = 128; enc_d = 24;
enc_body = 8.0;      // unit height without shafts and knobs (maker's drawing: 8 mm)
gap   = 0.3;         // clearance around the unit
T     = 3;           // panel thickness
lip   = 1.3;         // width of the stop lip around the top of the cut-out
enc_r = 4.0;         // corner radius of the unit (maker's drawing)
lip_t = 1.0;         // thickness of the lip (the top of the unit sits this much below the panel surface)

/* [Hooks for the 8Encoder] */
hook_x = [-40, 40];  // hook positions along the unit (from its centre)
hook_w = 8;          // hook width
hook_t = 1.2;        // arm thickness (thinner = softer)
hook_h = 1.0;        // how far the catch reaches under the unit
lead   = 30;         // ramp angle of the catch (from vertical), the unit pushes the hooks open
lock   = 12;         // the locking face falls this many degrees towards the tip (takes up height tolerance)
relief = 0.6;        // slot round each arm, up to 1 mm under the panel surface: makes the arm 2 mm longer (softer)

/* [Grove plug pocket at the left end] */
grove_l = 12; grove_w = 14; grove_d = 2;

/* [Lid snap] */
wall_t = 3;          // tray wall
wall_h = 20;         // height of the test wall
tw     = 10;         // tongue width
tl     = 12;         // tongue length below the panel
tt     = 1.4;        // tongue thickness
th     = 1.0;        // catch depth into the notch
tc     = 0.15;       // clearance of the catch in the notch
inset  = 0.2;        // gap between the tongue and the inner face of the wall

$fn = 32;
module rbox(w, d, h, r) linear_extrude(h) offset(r = r) offset(delta = -r) square([w, d], center = true);
cw = enc_w + 2 * gap;  cd = enc_d + 2 * gap;     // cut-out
SW = cw + 2 * 12;      SD = cd + 2 * 10;         // strip size
z_bot = T - lip_t - enc_body;                    // bottom of the unit (panel frame, z = 0 underside, z = T top)

// catch profile in the plane (inwards, z): locking face at z = 0, ramp below
function catch_p(h, c = 0) = [[-0.01, c], [h, c - h * tan(lock)], [h, -0.6], [-0.01, -0.6 - h / tan(lead)]];

module hook() {      // arm along -z on the outside of the cut-out wall, catch points inwards (+y here)
  translate([-hook_w / 2, -hook_t, z_bot - 0.6 - hook_h / tan(lead)]) cube([hook_w, hook_t, -z_bot + 0.6 + hook_h / tan(lead) + 0.01]);
  translate([-hook_w / 2, 0, z_bot]) rotate([90, 0, 90]) linear_extrude(hook_w) polygon(catch_p(hook_h));
}

module strip() difference() {
  union() {
    rbox(SW, SD, T, 4);
    for (x = hook_x, s = [-1, 1]) translate([x, s * cd / 2, 0]) mirror([0, s > 0 ? 1 : 0, 0]) hook();
  }
  translate([0, 0, -1]) rbox(cw, cd, 1 + T - lip_t, enc_r + gap);                          // body cut-out
  translate([0, 0, -1]) rbox(cw - 2 * lip, cd - 2 * lip, T + 2, enc_r + gap - lip);        // opening in the lip
  translate([-cw / 2 - grove_l + 0.01, -grove_w / 2, -1]) cube([grove_l, grove_w, grove_d + 1]);   // Grove plug
  for (x = hook_x, s = [-1, 1]) translate([x, s * cd / 2, 0]) mirror([0, s > 0 ? 1 : 0, 0])     // arm reliefs
    difference() {
      translate([-hook_w / 2 - relief, -hook_t - relief, -1]) cube([hook_w + 2 * relief, hook_t + relief, 1 + T - lip_t]);
      translate([-hook_w / 2, -hook_t, -2]) cube([hook_w, hook_t + 0.01, T + 2]);
    }
  translate([0, 0, T - 0.6]) linear_extrude(1)
    translate([cw / 2 + 10.5, SD / 2 - 6]) text(str("H", enc_body), size = 3, font = "Liberation Sans:style=Bold", halign = "right");
}

// wall piece: x along the wall, y = 0 inner face, y = wall_t outer face, z = 0 floor, top at wall_h
notch_z = wall_h - tl + 0.6 + (th + inset) / tan(lead);   // height of the locking face of the notch
module wall() difference() {
  union() {
    translate([0, 0, 0]) cube([40, wall_t, wall_h]);
    translate([0, -12, 0]) cube([40, 12.01, 2.4]);                  // foot so it stands on its own
  }
  // blind notch on the inner face
  translate([(40 - tw) / 2 - 0.5, -0.01, notch_z - 0.6 - (th + inset) / tan(lead) - tc]) cube([tw + 1, th + tc, 0.6 + (th + inset) / tan(lead) + 2 * tc]);
}

// panel corner: lies on the wall, tongue hangs down just inside the wall and its catch points outwards (+y)
module corner() {
  translate([20, -12, wall_h]) rbox(40, 30, T, 3);
  translate([(40 - tw) / 2, -inset - tt, wall_h - tl]) cube([tw, tt, tl + 0.01]);
  translate([(40 - tw) / 2, -inset, notch_z]) rotate([90, 0, 90]) linear_extrude(tw)
    polygon([[0, 0], [th + inset, -(th + inset) * tan(lock)], [th + inset, -0.6], [0, -0.6 - (th + inset) / tan(lead)]]);
}

module strip_print() translate([0, 0, T]) rotate([180, 0, 0]) strip();            // panel face down, hooks up
module corner_print() translate([0, 0, wall_h + T]) rotate([180, 0, 0]) corner(); // panel face down, tongue up

if (part == "strip") strip_print();
else if (part == "wall") wall();
else if (part == "corner") corner_print();
else if (part == "all") {
  strip_print();
  translate([-SW / 2, SD / 2 + 18, 0]) wall();
  translate([-SW / 2 + 55, SD / 2 + 32, 0]) corner_print();
}
else {
  color([0.2, 0.2, 0.22]) strip();
  color([0.4, 0.4, 0.45]) translate([0, 0, z_bot]) rbox(enc_w, enc_d, enc_body, enc_r);
  translate([0, 60, 0]) { color([0.15, 0.15, 0.16]) wall(); color([0.25, 0.25, 0.28]) corner(); }
}
