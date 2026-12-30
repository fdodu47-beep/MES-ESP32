// Snap-fit test pieces for the MES pro console (mes_console.scad) – DoeKlong
// Prints in about an hour in PETG, no supports. Everything on one plate:
//  1. encoder strip: a piece of panel (4 mm) that covers the 8Encoder. Only the knobs, the nine LEDs and the
//     fine switch show through (holes from the maker's drawing); the unit's raised top sits in a pocket underneath.
//  2. two clip bars: push the unit up against the panel, then push each bar up between its two sprung posts
//     until it clicks. The bars catch with a square edge (1.3 mm) instead of the unit's rounded edge, and a small pad
//     on each bar presses the unit up so it does not rattle. To take it out, bend the posts outwards and drop the bar.
// Parts: part = "all" (print layout) | "strip" | "bars" | "assembly"

part = "assembly";

/* [8Encoder, from the maker's drawing; Grove end at -x, LEDs at +y] */
enc_w = 128; enc_d = 24; enc_r = 4.0;
enc_body = 8.0;      // unit height without shafts and knobs
k0 = 23.4; pitch = 13;          // first shaft from the Grove end, shaft pitch
knob_hole = 11;      // knobs are 10 mm
led_y = 9.5;         // LEDs 2.5 mm in from the long edge, one beside each knob and one near the switch
led_x9 = 64 - 6.1;
led_d = 2.4;
show_switch = true;  // window for the fine switch near the far end
sw_x = 59; sw_l = 4; sw_w = 7;
// raised top of the unit (the rounded field round the knobs), pocket depth = 2 mm + 0.3
top_w = 20.5; top_x0 = -64 + 11.5; top_x1 = 64 - 1.0; top_h = 2.3;
gap   = 0.3;         // clearance round the unit
T     = 4;           // panel thickness (1.7 mm left over the raised top, which is 2 mm high – Frank measured)

/* [Clip bars and posts] */
post_x = [-40, 40];  // between the slots on the back of the unit
post_w = 8;          // post and bar width
post_t = 1.4;        // post thickness (thinner = softer)
catch_h = 1.4;       // how far the catch reaches under the bar
lead   = 30;         // ramp angle of the catch (from vertical)
lock   = 12;         // locking face falls this many degrees towards the tip
relief = 0.6;        // hidden slot round each post, up to 1 mm under the surface (longer, softer post)
bar_t  = 2.5;        // bar thickness
bar_play = 0.3;      // bar top below the unit; the pad bridges it
pad_h  = 0.6;        // pad on the bar, bends the bar a little to press the unit up

$fn = 40;
module rbox(w, d, h, r) linear_extrude(h) offset(r = r) offset(delta = -r) square([w, d], center = true);
cw = enc_w + 2 * gap;  cd = enc_d + 2 * gap;     // room for the unit
SW = cw + 2 * 10;      SD = cd + 2 * 10;         // strip size
lab = "Liberation Sans:style=Bold";
z_bot = -enc_body;                               // unit: top at the panel underside (z = 0), bottom here
z_bar = z_bot - bar_play - bar_t;                // bottom of the bars = locking face of the catches
function knob_x(i) = -enc_w / 2 + k0 + i * pitch;

function catch_p(h) = [[-0.01, 0], [h, -h * tan(lock)], [h, -0.6], [-0.01, -0.6 - h / tan(lead)]];
module post() {      // outside the unit at y = 0 .. -post_t, catch points inwards (+y)
  translate([-post_w / 2, -post_t, z_bar - 0.6 - catch_h / tan(lead)]) cube([post_w, post_t, -z_bar + 0.6 + catch_h / tan(lead) + 0.01]);
  translate([-post_w / 2, 0, z_bar]) rotate([90, 0, 90]) linear_extrude(post_w) polygon(catch_p(catch_h));
}
module guides() {    // short ribs that locate the unit; the Grove end stays open in the middle for the plug
  for (s = [-1, 1]) for (x0 = [-cw / 2 + 2, cw / 2 - 14])
    translate([x0, s > 0 ? cd / 2 : -cd / 2 - 1.2, -6]) cube([12, 1.2, 6.01]);
  translate([cw / 2, -6, -6]) cube([1.2, 12, 6.01]);
  for (s = [-1, 1]) translate([-cw / 2 - 1.2, s > 0 ? 7 : -11.5, -6]) cube([1.2, 4.5, 6.01]);
}
module strip() difference() {
  union() {
    rbox(SW, SD, T, 4);
    guides();
    for (x = post_x, s = [-1, 1]) translate([x, s * cd / 2, 0]) mirror([0, s > 0 ? 1 : 0, 0]) post();
  }
  translate([(top_x0 + top_x1) / 2, 0, -1]) rbox(top_x1 - top_x0 + 2 * gap, top_w, 1 + top_h, 4);    // pocket for the raised top
  for (i = [0 : 7]) translate([knob_x(i), 0, -1]) cylinder(d = knob_hole, h = T + 2);
  for (i = [0 : 7]) translate([knob_x(i), led_y, -1]) cylinder(d = led_d, h = T + 2);
  translate([led_x9, led_y, -1]) cylinder(d = led_d, h = T + 2);
  if (show_switch) translate([sw_x, 0, -1]) rbox(sw_l, sw_w, T + 2, 1);
  // chamfers round the knob holes
  for (i = [0 : 7]) translate([knob_x(i), 0, T - 0.6]) cylinder(d1 = knob_hole, d2 = knob_hole + 1.4, h = 0.61);
  // numbers in front of the knobs, 0.4 mm deep
  for (i = [0 : 7]) translate([knob_x(i), -cd / 2 - 6, T - 0.4]) linear_extrude(1)
    text(str(i + 1), size = 3.5, font = lab, halign = "center", valign = "center");
  for (x = post_x, s = [-1, 1]) translate([x, s * cd / 2, 0]) mirror([0, s > 0 ? 1 : 0, 0])     // post reliefs
    difference() {
      translate([-post_w / 2 - relief, -post_t - relief, -1]) cube([post_w + 2 * relief, post_t + relief, T]);
      translate([-post_w / 2, -post_t, -2]) cube([post_w, post_t + 0.01, T + 2]);
    }
}
// clip bar, top up: spans between the posts, pad in the middle presses the unit
module bar() {
  translate([-post_w / 2, -(cd - 0.2) / 2, 0]) cube([post_w, cd - 0.2, bar_t]);
  translate([-3, -3, bar_t - 0.01]) cube([6, 6, pad_h + 0.01]);
}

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
  for (x = post_x) color([0.6, 0.6, 0.65]) translate([x, 0, z_bar]) bar();
}
