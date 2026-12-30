// 8Encoder test piece for the MES pro console (mes_console.scad) – DoeKlong
// (file name from the first, snap-fit version; snapping did not hold, Frank chose screws from the back)
// Prints in about an hour in PETG, no supports. Everything on one plate:
//  1. encoder strip: a piece of panel (4 mm) that covers the 8Encoder. Only the knobs, the nine LEDs and the
//     fine switch show through (holes from the maker's drawing); the unit's raised top sits in a pocket underneath.
//  2. two bars across the back of the unit, each screwed into two posts with M3 x 10. No inserts: the screws cut their
//     own thread in the 2.6 mm core holes (turn slowly, do not overtighten). A small pad on each bar presses the unit
//     against the panel so it does not rattle.
// Parts: part = "all" (print layout) | "strip" | "bars" | "assembly"

part = "assembly";

/* [8Encoder, from the maker's drawing; Grove end at -x, LEDs at +y] */
enc_w = 128; enc_d = 24; enc_r = 4.0;
enc_body = 8.0;      // unit height without shafts and knobs
k0 = 23.4; pitch = 13;          // first shaft from the Grove end, shaft pitch
knob_hole = 11;      // knobs are 10 mm
led_y = 12 - 3.4;    // LEDs 3.4 mm in from the long edge, level with each knob and one level with the switch (drawing, measured to scale)
led_x9 = 64 - 5.0;
led_d = 2.4;
show_switch = true;  // window for the fine switch near the far end
sw_x = 64 - 5.0;    // switch centre 5 mm from the far end, on the centre line; it slides across (drawing, to scale)
sw_l = 5; sw_w = 8; // window; the top widens away from knob 8 so a fingernail gets at the slider
// raised top of the unit (the rounded field round the knobs), pocket depth = 2 mm + 0.3
top_w = 20.5; top_x0 = -64 + 11.5; top_x1 = 64 - 1.0; top_h = 2.3;
gap   = 0.3;         // clearance round the unit
T     = 4;           // panel thickness (1.7 mm left over the raised top, which is 2 mm high – Frank measured)

/* [Locating pins] */
pin_x = -64 + 12; pin_y = 8;  // the two 4.8 mm through holes at the Grove end, 16 mm apart, 12 mm from the end
pin_d = 4.4; pin_h = 3;

/* [Bars and posts] */
post_x = [-40, 40];  // between the slots on the back of the unit
post_y = enc_d / 2 + gap + 3.8;   // posts beside the unit
post_d = 7.5;
core_d = 2.6; core_h = 9;         // core hole for an M3 screw cutting its own thread (PETG); 7.5 mm of thread with M3 x 10
m3_d = 3.4;
bar_w = 8; bar_t = 2.5;
bar_play = 0.2;      // bar top below the unit
pad_h  = 0.6;        // pad on the bar: the screws bend the bar a little so it presses the unit up

$fn = 40;
module rbox(w, d, h, r) linear_extrude(h) offset(r = r) offset(delta = -r) square([w, d], center = true);
cw = enc_w + 2 * gap;  cd = enc_d + 2 * gap;     // room for the unit
SW = cw + 2 * 10;      SD = cd + 2 * 10;         // strip size
lab = "Liberation Sans:style=Bold";
z_bot = -enc_body;                               // unit: top at the panel underside (z = 0), bottom here
z_bar = z_bot - bar_play;                        // bottom of the posts = top of the bars
function knob_x(i) = -enc_w / 2 + k0 + i * pitch;

module post() difference() {
  translate([0, 0, z_bar]) cylinder(d = post_d, h = -z_bar + 0.01);
  translate([0, 0, z_bar - 0.01]) cylinder(d = core_d, h = core_h);
  translate([0, 0, z_bar - 0.01]) cylinder(d1 = core_d + 0.8, d2 = core_d, h = 0.4);   // lead-in
}
module guides() {    // short ribs that locate the unit; the Grove end stays open in the middle for the plug
  for (s = [-1, 1]) for (x0 = [-cw / 2 + 2, cw / 2 - 14])
    translate([x0, s > 0 ? cd / 2 : -cd / 2 - 1.2, -6]) cube([12, 1.2, 6.01]);
  translate([cw / 2, -6, -6]) cube([1.2, 12, 6.01]);
  for (s = [-1, 1]) translate([-cw / 2 - 1.2, s > 0 ? 7 : -11.5, -6]) cube([1.2, 4.5, 6.01]);
}
// enc_add / enc_cut are also used by mes_console.scad (panel top at z = T, underside at z = 0)
module enc_add() {
  guides();
  for (sy = [-1, 1]) translate([pin_x, sy * pin_y, -pin_h]) cylinder(d = pin_d, h = pin_h + 0.01);   // locating pins
  for (x = post_x, s = [-1, 1]) translate([x, s * post_y, 0]) post();
}
module strip() difference() {
  union() { rbox(SW, SD, T, 4); enc_add(); }
  enc_cut();
}
module enc_cut() {
  translate([(top_x0 + top_x1) / 2, 0, -1]) rbox(top_x1 - top_x0 + 2 * gap, top_w, 1 + top_h, 4);    // pocket for the raised top
  for (i = [0 : 7]) translate([knob_x(i), 0, -1]) cylinder(d = knob_hole, h = T + 2);
  for (i = [0 : 7]) translate([knob_x(i), led_y, -1]) cylinder(d = led_d, h = T + 2);
  translate([led_x9, led_y, -1]) cylinder(d = led_d, h = T + 2);
  if (show_switch) {
    translate([sw_x, 0, -1]) rbox(sw_l, sw_w, T + 2, 1);
    translate([sw_x, 0, T - 1.5]) hull() { rbox(sw_l, sw_w, 0.01, 1); translate([1.2, 0, 1.5]) rbox(sw_l + 2.4, sw_w + 3, 0.01, 2); }
  }
  // chamfers round the knob holes
  for (i = [0 : 7]) translate([knob_x(i), 0, T - 0.6]) cylinder(d1 = knob_hole, d2 = knob_hole + 1.4, h = 0.61);
  // numbers in front of the knobs, 0.4 mm deep
  for (i = [0 : 7]) translate([knob_x(i), -cd / 2 - 6, T - 0.4]) linear_extrude(1)
    text(str(i + 1), size = 3.5, font = lab, halign = "center", valign = "center");
}
// bar, top up: across the back of the unit, screwed into two posts; pad in the middle presses the unit
module bar() difference() {
  union() {
    linear_extrude(bar_t) offset(r = 2) offset(delta = -2) square([bar_w, 2 * post_y + post_d], center = true);
    translate([-3, -3, bar_t - 0.01]) cube([6, 6, pad_h + 0.01]);
  }
  for (s = [-1, 1]) translate([0, s * post_y, -1]) cylinder(d = m3_d, h = bar_t + 2);
}

module enc_bar() bar();
module enc_bars_in_place() for (x = post_x) translate([x, 0, z_bar]) mirror([0, 0, 1]) bar();
module enc_unit_mock() {
  color([0.4, 0.4, 0.45]) translate([0, 0, z_bot]) rbox(enc_w, enc_d, enc_body, enc_r);
  for (i = [0 : 7]) color([0.85, 0.85, 0.85]) translate([knob_x(i), 0, T]) cylinder(d = 10, h = 25 - enc_body - T);
}
function enc_strip() = [SW, SD];

module strip_print() translate([0, 0, T]) rotate([180, 0, 0]) strip();            // panel face down, posts up

if (part == "strip") strip_print();
else if (part == "bars") for (i = [0, 1]) translate([i * 14, 0, 0]) bar();
else if (part == "all") {
  strip_print();
  for (i = [0, 1]) translate([-20 + i * 40, SD / 2 + 20, 0]) rotate([0, 0, 90]) bar();
}
else {
  color([0.2, 0.2, 0.22]) strip();
  color([0.4, 0.4, 0.45]) translate([0, 0, z_bot]) rbox(enc_w, enc_d, enc_body, enc_r);
  for (i = [0 : 7]) color([0.85, 0.85, 0.85]) translate([knob_x(i), 0, T]) cylinder(d = 10, h = 25 - enc_body - T);
  for (x = post_x) color([0.6, 0.6, 0.65]) translate([x, 0, z_bar]) mirror([0, 0, 1]) bar();
}
